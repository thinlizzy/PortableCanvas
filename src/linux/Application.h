#ifndef PORTABLE_CANVAS_APPLICATION_IMPL_2607301741_H
#define PORTABLE_CANVAS_APPLICATION_IMPL_2607301741_H

#include <X11/Xlib.h>

#include <unordered_map>

namespace pc {

class Window;

// the X11 application state every backend file shares: one display
// connection, its input method and the live windows
class ApplicationImpl {
public:
	bool running;
	Display * display;
	XIM inputMethod;
	Atom wmDeleteWindow;
	Atom repaintMessage;
	Atom closeMessage;
	// X11 window ids of the live pc::Windows
	std::unordered_map<::Window,Window> windows;

	ApplicationImpl();
	~ApplicationImpl();

	// routes one X11 event to its pc::Window, erasing the window when its
	// accepted close is done dispatching
	void dispatchEvent(XEvent & event);

	// destroys the pc::Window and its X11 window; stops the application when
	// the last one goes away
	void destroyWindow(::Window xwindow);
};

ApplicationImpl * getApplicationInstance();

}

#endif
