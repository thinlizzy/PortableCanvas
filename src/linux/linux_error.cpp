#include "linux_error.h"

#include <X11/Xlib.h>

#include <mutex>
#include <string>

namespace pc {
	namespace {
		std::mutex g_errorMutex;
		Display * g_errorDisplay = nullptr;
		XErrorEvent g_lastError;
		bool g_hasError = false;

		int handleError(Display * display, XErrorEvent * event) {
			std::lock_guard lock(g_errorMutex);
			g_errorDisplay = display;
			g_lastError = *event;
			g_hasError = true;
			return 0;
		}
	}

	void installXErrorHandler() {
		XSetErrorHandler(handleError);
	}

	void checkXError(Display * display) {
		// force the server to report queued async errors before inspecting
		XSync(display,False);
		std::lock_guard lock(g_errorMutex);
		if( ! g_hasError ) return;
		g_hasError = false;
		char text[256] = {};
		XGetErrorText(g_errorDisplay,g_lastError.error_code,text,sizeof(text));
		throw X11Error(std::string("X11 error: ") + text + " (request " + std::to_string(g_lastError.request_code) + "." + std::to_string(g_lastError.minor_code) + ")");
	}

	void throwXError(const char * what) {
		throw X11Error(std::string(what) + ": X11 request failed");
	}
}
