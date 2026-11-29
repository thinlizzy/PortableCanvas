#ifndef PORTABLE_CANVAS_GL_CONTEXT_2607301647_H
#define PORTABLE_CANVAS_GL_CONTEXT_2607301647_H

#include "src/base/CallBeforeExit.h"

#include <GL/glx.h>

#include <functional>
#include <stdexcept>
#include <type_traits>

namespace pc {

// Owns one X11 window's GLX rendering context. The current-context state is
// per-thread, so operations borrow it through withCurrent() and restore
// whatever context was current before.
class GlContext {
	Display * display_;
	Window window_;
	GLXContext ctx_;

	void init();

public:
	GlContext(Display * display, Window window, GLXFBConfig config);
	~GlContext();

	GlContext(GlContext const &) = delete;
	GlContext & operator=(GlContext const &) = delete;

	Display * xDisplay() const {
		return display_;
	}
	Window xWindow() const {
		return window_;
	}

	// Destroys the GLX context. Safe to call more than once; images keep a
	// share of this object and check valid() before touching the GPU.
	void invalidate();
	bool valid() const { return ctx_ != nullptr; }

	template<typename F>
	auto withCurrent(F && f) -> std::invoke_result_t<F> {
		if( ! valid() ) throw std::runtime_error("trying to use an invalid context");
		GLXContext previous = glXGetCurrentContext();
		GLXDrawable previousDrawable = glXGetCurrentDrawable();
		if( previous != ctx_ && glXMakeCurrent(display_,window_,ctx_) == False ) throw std::runtime_error("glXMakeCurrent failed");
		auto guard = CallBeforeExit([&]() {
			if( previous != nullptr ) {
				glXMakeCurrent(display_,previousDrawable,previous);
			} else {
				glXMakeCurrent(display_,None,nullptr);
			}
		});
		return std::invoke(f);
	}

	void swapBuffers();

	// Picks the first double-buffered RGBA visual usable for GL windows.
	static GLXFBConfig chooseConfig(Display * display, int screen);
};

}

#endif
