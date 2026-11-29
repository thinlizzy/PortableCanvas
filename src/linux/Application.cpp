#include "Application.h"
#include "WindowImpl.h"
#include "linux_error.h"

#include "src/base/Application.h"
#include "src/base/Window.h"

#include <X11/Xlib.h>

#include <poll.h>

#include <memory>
#include <stdexcept>
#include <vector>

namespace pc {

ApplicationImpl * applicationImplSingleton = nullptr;  // the display connection is process-wide, so we need a singleton :(

ApplicationImpl * getApplicationInstance() {
	if( applicationImplSingleton != nullptr ) throw std::runtime_error("can't create two or more Application instances");
	return applicationImplSingleton = new ApplicationImpl();
}

Application::Application(): impl(getApplicationInstance()) {
}

Application::~Application() {
	impl.reset();
	applicationImplSingleton = nullptr;
}

auto Application::createWindow(WindowParameters parameters) -> Window & {
	auto windowImpl = std::make_unique<WindowImpl>(parameters,*impl);
	auto xwindow = windowImpl->xWindow();
	auto [it,inserted] = impl->windows.try_emplace(xwindow,windowImpl.get());
	if( ! inserted ) throw std::runtime_error("window already registered");

	windowImpl.release();
	return it->second;
}

void ApplicationImpl::dispatchEvent(XEvent & event) {
	if( event.type == MappingNotify ) {
		XRefreshKeyboardMapping(&event.xmapping);
		return;
	}
	auto it = windows.find(event.xany.window);
	if( it == windows.end() ) return;

	auto & windowImpl = *it->second.impl;
	windowImpl.processEvent(event);
	if( windowImpl.closeRequested ) {
		destroyWindow(event.xany.window);
	}
}

void Application::processMessages() {
	auto & app = *impl;
	while( XPending(app.display) > 0 ) {
		XEvent event;
		XNextEvent(app.display,&event);
		app.dispatchEvent(event);
	}
	// the timer handlers may close windows, so iterate over a snapshot
	std::vector<::Window> armed;
	for( auto && [xwindow,window] : app.windows ) {
		if( window.impl->timerActive() ) {
			armed.push_back(xwindow);
		}
	}
	for( auto xwindow : armed ) {
		auto it = app.windows.find(xwindow);
		if( it == app.windows.end() ) continue;
		it->second.impl->notifyTimer();
		if( it->second.impl->closeRequested ) {
			app.destroyWindow(xwindow);
		}
	}
}

void Application::run() {
	auto & app = *impl;
	do {
		std::vector<pollfd> fds;
		fds.push_back(pollfd{.fd = ConnectionNumber(app.display),.events = POLLIN,.revents = 0});
		for( auto && [xwindow,window] : app.windows ) {
			if( window.impl->timerActive() ) {
				fds.push_back(pollfd{.fd = window.impl->timerFileDescriptor(),.events = POLLIN,.revents = 0});
			}
		}
		poll(fds.data(),nfds_t(fds.size()),-1);
		processMessages();
	} while( app.running );
}

void Application::stop() {
	impl->running = false;
	// TODO wake up run() when it is blocked in poll?
}

// ApplicationImpl

ApplicationImpl::ApplicationImpl():
	running(true),
	display(nullptr),
	inputMethod(nullptr),
	wmDeleteWindow(0),
	repaintMessage(0),
	closeMessage(0)
{
	XInitThreads();
	display = XOpenDisplay(nullptr);
	if( display == nullptr ) throw std::runtime_error("could not open the X11 display");

	try {
		installXErrorHandler();
		wmDeleteWindow = XInternAtom(display,"WM_DELETE_WINDOW",False);
		repaintMessage = XInternAtom(display,"PORTABLE_CANVAS_REPAINT",False);
		closeMessage = XInternAtom(display,"PORTABLE_CANVAS_CLOSE",False);
		// the UTF-8 input method modifiers make dead keys and compose work
		if( XSetLocaleModifiers("") != nullptr ) {
			inputMethod = XOpenIM(display,nullptr,nullptr,nullptr);
		}
	} catch(...) {
		XCloseDisplay(display);
		display = nullptr;
		throw;
	}
}

ApplicationImpl::~ApplicationImpl() {
	// move the map out first: destroying the windows sends X11 events, and
	// dispatchEvent must not observe the map while it is being cleared
	auto doomed = std::move(windows);
	doomed.clear();
	if( inputMethod != nullptr ) {
		XCloseIM(inputMethod);
	}
	if( display != nullptr ) {
		XCloseDisplay(display);
	}
}

void ApplicationImpl::destroyWindow(::Window xwindow) {
	windows.erase(xwindow);
	if( windows.empty() ) {
		// application is no longer running after the last window is destroyed
		running = false;
	}
}

}
