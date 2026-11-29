#ifndef PORTABLE_CANVAS_LINUX_ERROR_2607301647_H
#define PORTABLE_CANVAS_LINUX_ERROR_2607301647_H

#include <stdexcept>
#include <string>

struct _XDisplay;
typedef struct _XDisplay Display;

namespace pc {
	// Installs an error handler that records the last X11 protocol error so
	// callers can turn it into an exception instead of letting libX11 kill
	// the process. Call once, before any window creation.
	void installXErrorHandler();

	// Throws std::runtime_error describing the last recorded X11 error if
		// one was reported since the previous clear. Syncs with the server
		// first so queued async errors are taken into account.
		void checkXError(Display * display);

	[[noreturn]] void throwXError(const char * what);

	struct X11Error: std::runtime_error {
		using std::runtime_error::runtime_error;
	};
}

#endif
