#include "WindowImpl.h"
#include "FontImpl.h"
#include "GlContext.h"
#include "ImageImpl.h"
#include "LinuxCanvasImpl.h"
#include "LinuxSurfaceImpl.h"
#include "linux_error.h"
#include "src/base/CallBeforeExit.h"
#include "src/base/Point.h"
#include "src/base/Rect.h"
#include "src/base/Surface.h"
#include "src/base/Utf8.h"
#include "src/gl/GlExt.h"
#include "src/gl/OpenGL.h"

#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include <sys/timerfd.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>
#include <variant>

namespace pc {

namespace {

constexpr int kDefaultWidth = 640;
constexpr int kDefaultHeight = 480;

std::string nameToUtf8(WindowParameters const & parameters) {
	std::string result;
	std::visit([&](auto && s) {
		using T = std::decay_t<decltype(s)>;
		if constexpr( std::is_same_v<T,std::string> ) {
			result = s;
		}
		else if constexpr( std::is_same_v<T,std::wstring> ) {
			for( auto ch : s ) {
				result += Utf8::encode(static_cast<std::uint32_t>(ch));
			}
		}
	},parameters.name);
	return result;
}

void resizeOpenGLContext(int width, int height) {
	glViewport(0,0,width,height);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(
		0.0f,float(width),   // left,right
		float(height),0.0f,  // bottom,top
		0.0f,1.0f);          // zNear,zFar
	glMatrixMode(GL_MODELVIEW);
}

Key keysymToKey(KeySym sym) {
	if( sym >= XK_a && sym <= XK_z ) return static_cast<Key>(static_cast<int>(Key::a) + int(sym - XK_a));
	if( sym >= XK_A && sym <= XK_Z ) return static_cast<Key>(static_cast<int>(Key::a) + int(sym - XK_A));
	if( sym >= XK_0 && sym <= XK_9 ) return static_cast<Key>(static_cast<int>(Key::digit0) + int(sym - XK_0));
	if( sym >= XK_F1 && sym <= XK_F12 ) return static_cast<Key>(static_cast<int>(Key::f1) + int(sym - XK_F1));
	if( sym >= XK_F13 && sym <= XK_F24 ) return static_cast<Key>(static_cast<int>(Key::f13) + int(sym - XK_F13));
	if( sym >= XK_KP_0 && sym <= XK_KP_9 ) return static_cast<Key>(static_cast<int>(Key::numpad0) + int(sym - XK_KP_0));
	switch( sym ) {
		case XK_Escape: return Key::escape;
		case XK_Return: return Key::enter;
		case XK_KP_Enter: return Key::numpadEnter;
		case XK_Tab: return Key::tab;
		case XK_BackSpace: return Key::backspace;
		case XK_Delete: return Key::deleteKey;
		case XK_Insert: return Key::insert;
		case XK_Home: return Key::home;
		case XK_End: return Key::end;
		case XK_Prior: return Key::pageUp;
		case XK_Next: return Key::pageDown;
		case XK_Left: return Key::left;
		case XK_Right: return Key::right;
		case XK_Up: return Key::up;
		case XK_Down: return Key::down;
		case XK_space: return Key::space;
		case XK_KP_Multiply: return Key::numpadMultiply;
		case XK_KP_Add: return Key::numpadAdd;
		case XK_KP_Separator: return Key::numpadSeparator;
		case XK_KP_Subtract: return Key::numpadSubtract;
		case XK_KP_Decimal: return Key::numpadDecimal;
		case XK_KP_Divide: return Key::numpadDivide;
		case XK_KP_Insert: return Key::numpad0;
		case XK_KP_Home: return Key::home;
		case XK_KP_End: return Key::end;
		case XK_KP_Prior: return Key::pageUp;
		case XK_KP_Next: return Key::pageDown;
		case XK_KP_Left: return Key::left;
		case XK_KP_Right: return Key::right;
		case XK_KP_Up: return Key::up;
		case XK_KP_Down: return Key::down;
		case XK_KP_Delete: return Key::deleteKey;
		case XK_minus: return Key::minus;
		case XK_equal: return Key::equals;
		case XK_bracketleft: return Key::leftBracket;
		case XK_bracketright: return Key::rightBracket;
		case XK_semicolon: return Key::semicolon;
		case XK_apostrophe: return Key::quote;
		case XK_grave: return Key::backtick;
		case XK_backslash: return Key::backslash;
		case XK_comma: return Key::comma;
		case XK_period: return Key::period;
		case XK_slash: return Key::slash;
		// shifted forms of the punctuation keys report different keysyms but
		// the same physical key as the ones above
		case XK_plus: return Key::equals;
		case XK_asciitilde: return Key::backtick;
		case XK_colon: return Key::semicolon;
		case XK_quotedbl: return Key::quote;
		case XK_less: return Key::comma;
		case XK_greater: return Key::period;
		case XK_question: return Key::slash;
		case XK_bar: return Key::backslash;
		case XK_braceleft: return Key::leftBracket;
		case XK_braceright: return Key::rightBracket;
		case XK_exclam: return Key::digit1;
		case XK_at: return Key::digit2;
		case XK_numbersign: return Key::digit3;
		case XK_dollar: return Key::digit4;
		case XK_percent: return Key::digit5;
		case XK_asciicircum: return Key::digit6;
		case XK_ampersand: return Key::digit7;
		case XK_asterisk: return Key::digit8;
		case XK_parenleft: return Key::digit9;
		case XK_parenright: return Key::digit0;
		case XK_Shift_L: return Key::leftShift;
		case XK_Shift_R: return Key::rightShift;
		case XK_Control_L: return Key::leftControl;
		case XK_Control_R: return Key::rightControl;
		case XK_Alt_L: return Key::leftAlt;
		case XK_Alt_R: return Key::rightAlt;
		case XK_Meta_L: return Key::leftWin;
		case XK_Super_L: return Key::leftWin;
		case XK_Super_R: return Key::rightWin;
		case XK_Caps_Lock: return Key::capsLock;
		case XK_Num_Lock: return Key::numLock;
		case XK_Scroll_Lock: return Key::scrollLock;
		case XK_Print: return Key::printScreen;
		case XK_Pause: return Key::pause;
		case XK_Menu: return Key::menu;
		case XK_Clear: return Key::clear;
		case XK_Help: return Key::help;
		case XK_Select: return Key::select;
		case XK_Execute: return Key::execute;
		default: return Key::unknown;
	}
}

KeyModifiers modifiersFromState(unsigned state) {
	return KeyModifiers{
		.controlPressed = (state & ControlMask) != 0,
		.shiftPressed = (state & ShiftMask) != 0,
		.altPressed = (state & Mod1Mask) != 0
	};
}

MouseHits mouseHitsFromButton(unsigned button, unsigned state) {
	MouseHits result = {};
	switch( button ) {
		case Button1: result.button = MouseButton::left; break;
		case Button2: result.button = MouseButton::middle; break;
		case Button3: result.button = MouseButton::right; break;
		default: return result;
	}
	result.controlPressed = (state & ControlMask) != 0;
	result.shiftPressed = (state & ShiftMask) != 0;
	return result;
}

MouseHits mouseHitsFromMotion(unsigned state) {
	MouseHits result = {};
	if( state & Button1Mask ) {
		result.button = MouseButton::left;
	}
	else if( state & Button2Mask ) {
		result.button = MouseButton::middle;
	}
	else if( state & Button3Mask ) {
		result.button = MouseButton::right;
	}
	result.controlPressed = (state & ControlMask) != 0;
	result.shiftPressed = (state & ShiftMask) != 0;
	return result;
}

template<typename Event>
Point eventPoint(Event const & event) {
	return Point{.x = event.x, .y = event.y};
}

}

WindowImpl::WindowImpl(WindowParameters parameters, ApplicationImpl & application):
	display_(application.display),
	window_(0),
	app(&application),
	size_{
		.width = parameters.isDefaultDimensions() ? kDefaultWidth : parameters.dimensions.width,
		.height = parameters.isDefaultDimensions() ? kDefaultHeight : parameters.dimensions.height
	},
	gl(nullptr),
	visible(false)
{
	auto screen = DefaultScreen(display_);
	auto config = GlContext::chooseConfig(display_,screen);
	int visualId = 0;
	glXGetFBConfigAttrib(display_,config,GLX_VISUAL_ID,&visualId);
	XVisualInfo probe = {};
	probe.visualid = visualId;
	int found = 0;
	auto info = XGetVisualInfo(display_,VisualIDMask,&probe,&found);
	if( info == nullptr ) throw std::runtime_error("the selected GLX visual has no X11 VisualInfo");
	auto guard = CallBeforeExit([&] { XFree(info); });
	colormap = XCreateColormap(display_,RootWindow(display_,screen),info->visual,AllocNone);
	if( colormap == 0 ) throw std::runtime_error("XCreateColormap failed");
	XSetWindowAttributes attrs = {};
	attrs.colormap = colormap;
	attrs.background_pixel = BlackPixel(display_,screen);
	attrs.border_pixel = 0;
	attrs.event_mask =
		ExposureMask|StructureNotifyMask|VisibilityChangeMask|PropertyChangeMask|
		KeyPressMask|KeyReleaseMask|ButtonPressMask|ButtonReleaseMask|
		PointerMotionMask|ButtonMotionMask;
	window_ = XCreateWindow(
		display_,RootWindow(display_,screen),
		0,0,
		size_.width,size_.height,
		0,info->depth,InputOutput,info->visual,
		CWBackPixel|CWBorderPixel|CWColormap|CWEventMask,
		&attrs
	);
	if( window_ == 0 ) throw std::runtime_error("XCreateWindow failed");

	try {
		auto title = nameToUtf8(parameters);
		XStoreName(display_,window_,title.c_str());
		XClassHint classHint = {const_cast<char *>("portable-canvas"),const_cast<char *>("PortableCanvas")};
		XSetClassHint(display_,window_,&classHint);
		XSetWMProtocols(display_,window_,&app->wmDeleteWindow,1);
		XkbSetDetectableAutoRepeat(display_,True,nullptr);
		timerFd = timerfd_create(CLOCK_MONOTONIC,TFD_CLOEXEC);
		if( timerFd < 0 ) throw std::runtime_error(std::strerror(errno));
		gl = std::make_shared<GlContext>(display_,window_,config);
		gl->withCurrent([&] { resizeOpenGLContext(size_.width,size_.height); });
		if( app->inputMethod != nullptr ) {
			inputContext = XCreateIC(
				app->inputMethod,
				XNInputStyle,XPreeditNothing|XStatusNothing,
				XNClientWindow,window_,
				XNFocusWindow,window_,
				nullptr
			);
		}
		XMapWindow(display_,window_);
		visible = true;
	} catch(...) {
		releaseGl();
		if( timerFd >= 0 ) {
			::close(timerFd);
			timerFd = -1;
		}
		XDestroyWindow(display_,window_);
		window_ = 0;
		throw;
	}
	checkXError(display_);
}

WindowImpl::~WindowImpl() {
	releaseGl();
	if( inputContext != nullptr ) {
		XDestroyIC(inputContext);
		inputContext = nullptr;
	}
	if( timerFd >= 0 ) {
		::close(timerFd);
		timerFd = -1;
	}
	if( window_ != 0 ) {
		XUnmapWindow(display_,window_);
		XDestroyWindow(display_,window_);
		if( colormap != 0 ) {
			XFreeColormap(display_,colormap);
			colormap = 0;
		}
		XSync(display_,False);
		window_ = 0;
	}
}

void WindowImpl::releaseGl() {
	gl.reset();
}

void WindowImpl::requestClose() {
	if( ! dispatchClose() ) return;
	visible = false;
	closeRequested = true;
}

void WindowImpl::paintNow() {
	if( ! gl ) return;
	gl->withCurrent([&] {
		resizeOpenGLContext(size_.width,size_.height);
		// a swap does not reliably preserve the previous frame in the back
		// buffer, so a repaint clipped to the damaged region would paint
		// onto stale pixels; every paint redraws the whole window instead
		auto canvas = LinuxCanvasImpl(std::nullopt);
		dispatchPaint(canvas,Rect{
			.leftTop = Point{.x = 0, .y = 0},
			.rightBottom = Point{.x = size_.width, .y = size_.height}
		});
	});
}

void WindowImpl::handleClientMessage(XClientMessageEvent const & event) {
	if( event.message_type == app->repaintMessage ) {
		paintNow();
		return;
	}
	if( event.message_type == app->closeMessage || event.message_type == app->wmDeleteWindow ) {
		requestClose();
	}
}

void WindowImpl::processEvent(XEvent & event) {
	switch( event.type ) {
		case Expose:
			// count is the number of Expose events still queued for this
			// window, so the repaint is deferred until the last one arrives
			if( event.xexpose.count == 0 ) {
				paintNow();
			}
			break;
		case ClientMessage:
			handleClientMessage(event.xclient);
			break;
		case ConfigureNotify:
			if( event.xconfigure.width != size_.width || event.xconfigure.height != size_.height ) {
				size_.width = event.xconfigure.width;
				size_.height = event.xconfigure.height;
			}
			break;
		case KeyPress: {
			if( XFilterEvent(&event,window_) ) break;
			char buffer[64];
			KeySym keysym = NoSymbol;
			KeyStatus status = NoSuccess;
			int length = 0;
			if( inputContext != nullptr ) {
				length = Xutf8LookupString(inputContext,&event.xkey,buffer,sizeof(buffer),&keysym,&status);
			} else {
				length = XLookupString(&event.xkey,buffer,sizeof(buffer),&keysym,nullptr);
			}
			if( keysym == NoSymbol && event.xkey.keycode != 0 ) {
				keysym = XkbKeycodeToKeysym(display_,event.xkey.keycode,0,0);
			}
			dispatchKeyDown(keysymToKey(keysym),modifiersFromState(event.xkey.state));
			if( status == XBufferOverflow || length <= 0 ) break;
			if( inputContext != nullptr ) {
				for( auto codePoint : Utf8::decode(std::string_view(buffer,size_t(length))) ) {
					dispatchChar(codePoint);
				}
				break;
			}
			// without an input context XLookupString only reports Latin-1
			auto byte = static_cast<unsigned char>(buffer[0]);
			if( length == 1 && byte < 0x80 ) {
				dispatchChar(byte);
			}
			break;
		}
		case ButtonPress:
			if( event.xbutton.button >= Button4 && event.xbutton.button <= Button5 ) {
				// the wheel reports one notch per press: 4 is away from the
				// user and 5 towards
				int lines = event.xbutton.button == Button4 ? 1 : -1;
				dispatchMouseWheel(lines,eventPoint(event.xbutton));
				break;
			}
			dispatchMouseDown(mouseHitsFromButton(event.xbutton.button,event.xbutton.state),eventPoint(event.xbutton));
			break;
		case ButtonRelease:
			if( event.xbutton.button > Button3 ) break;
			dispatchMouseUp(mouseHitsFromButton(event.xbutton.button,event.xbutton.state),eventPoint(event.xbutton));
			break;
		case MotionNotify:
			dispatchMouseMove(mouseHitsFromMotion(event.xmotion.state),eventPoint(event.xmotion));
			break;
		default:
			break;
	}
}

void WindowImpl::invalidate(Rect region) {
	XClearArea(display_,window_,region.leftTop.x,region.leftTop.y,region.rightBottom.x - region.leftTop.x,region.rightBottom.y - region.leftTop.y,True);
}

void WindowImpl::repaint() {
	XEvent event = {};
	event.xclient.type = ClientMessage;
	event.xclient.window = window_;
	event.xclient.message_type = app->repaintMessage;
	event.xclient.format = 32;
	XSendEvent(display_,window_,False,NoEventMask,&event);
}

void WindowImpl::close() {
	if( window_ == 0 ) return;
	XEvent event = {};
	event.xclient.type = ClientMessage;
	event.xclient.window = window_;
	event.xclient.message_type = app->closeMessage;
	event.xclient.format = 32;
	XSendEvent(display_,window_,False,NoEventMask,&event);
}

void WindowImpl::startTimer(int milliseconds) {
	if( window_ == 0 ) throw std::runtime_error("window is not valid");
	stopTimer();
	itimerspec due = {};
	due.it_value.tv_sec = milliseconds / 1000;
	due.it_value.tv_nsec = long(milliseconds % 1000) * 1000000;
	due.it_interval = due.it_value;
	if( timerfd_settime(timerFd,0,&due,nullptr) != 0 ) throw std::runtime_error(std::strerror(errno));
	timerArmed = true;
}

void WindowImpl::stopTimer() {
	if( ! timerArmed ) return;
	itimerspec stop = {};
	timerfd_settime(timerFd,0,&stop,nullptr);
	timerArmed = false;
}

void WindowImpl::notifyTimer() {
	unsigned long long fired = 0;
	auto readResult = ::read(timerFd,&fired,sizeof(fired));
	(void)readResult;
	dispatchTimer();
}

Image WindowImpl::createImage(Dimensions dimensions, BytesPerPixel bpp, ImageBuffer bytes) {
	if( ! gl ) throw std::runtime_error("window has no OpenGL context");
	return Image(std::make_unique<ImageImpl>(gl,dimensions,bpp,bytes));
}

Font WindowImpl::createFont(FontParameters const & parameters) {
	if( ! gl ) throw std::runtime_error("window has no OpenGL context");
	return Font(std::make_unique<FontImpl>(gl,parameters));
}

bool WindowImpl::canCreateSurface() const {
	if( ! gl ) return false;
	try {
		// the entry-point cache resolves against the window's own context
		return gl->withCurrent([] { return GlExt::instance().hasFramebuffers(); });
	} catch(...) {
		return false;
	}
}

Surface WindowImpl::createSurface(Dimensions dimensions) {
	if( ! gl ) throw std::runtime_error("window has no OpenGL context");
	return Surface(std::make_unique<LinuxSurfaceImpl>(gl,dimensions));
}

}
