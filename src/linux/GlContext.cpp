#include "GlContext.h"
#include "src/gl/GlExt.h"
#include "src/gl/OpenGL.h"

#include <GL/glxext.h>

#include <stdexcept>

namespace pc {

namespace {

PFNGLXCREATECONTEXTATTRIBSARBPROC createContextAttribs(Display * display) {
	auto address = reinterpret_cast<void (*)()>(glXGetProcAddressARB(reinterpret_cast<const unsigned char *>("glXCreateContextAttribsARB")));
	if( address == nullptr ) return nullptr;
	return reinterpret_cast<PFNGLXCREATECONTEXTATTRIBSARBPROC>(address);
}

GLXContext createContext(Display * display, GLXFBConfig config) {
	auto create = createContextAttribs(display);
	if( create != nullptr ) {
		// ask for a compatibility-profile context: the backend draws with
		// the legacy immediate-mode pipeline
		int attribs[] = {
			GLX_CONTEXT_MAJOR_VERSION_ARB,1,
			GLX_CONTEXT_MINOR_VERSION_ARB,2,
			GLX_CONTEXT_PROFILE_MASK_ARB,GLX_CONTEXT_COMPATIBILITY_PROFILE_BIT_ARB,
			None,
		};
		auto ctx = create(display,config,None,False,attribs);
		if( ctx != nullptr ) return ctx;
	}
	auto info = glXGetVisualFromFBConfig(display,config);
	if( info == nullptr ) throw std::runtime_error("glXGetVisualFromFBConfig failed");
	auto ctx = glXCreateContext(display,info,None,True);
	XFree(info);
	if( ctx == nullptr ) throw std::runtime_error("glXCreateContext failed");
	return ctx;
}

}

GLXFBConfig GlContext::chooseConfig(Display * display, int screen) {
	int attribs[] = {
		GLX_X_RENDERABLE,True,
		GLX_DRAWABLE_TYPE,GLX_WINDOW_BIT,
		GLX_RENDER_TYPE,GLX_RGBA_BIT,
		GLX_DOUBLEBUFFER,True,
		GLX_RED_SIZE,8,
		GLX_GREEN_SIZE,8,
		GLX_BLUE_SIZE,8,
		GLX_ALPHA_SIZE,8,
		None,
	};
	int count = 0;
	auto configs = glXChooseFBConfig(display,screen,attribs,&count);
	if( configs == nullptr || count == 0 ) throw std::runtime_error("no double-buffered RGBA GLX visual available");
	// prefer a config that can also back a 32-bit ARGB colormap
		GLXFBConfig chosen = configs[0];
	for( int i = 0; i < count; i++ ) {
		int visualId = 0;
		glXGetFBConfigAttrib(display,configs[i],GLX_VISUAL_ID,&visualId);
		XVisualInfo probe = {};
		probe.visualid = visualId;
		int found = 0;
		auto info = XGetVisualInfo(display,VisualIDMask,&probe,&found);
		if( info != nullptr ) {
			auto depth = info->depth;
			XFree(info);
				if( depth == 32 ) {
					chosen = configs[i];
					break;
				}
		}
	}
		XFree(configs);
		return chosen;
}

GlContext::GlContext(Display * display, Window window, GLXFBConfig config):
	display_(display),
	window_(window),
	ctx_(createContext(display,config))
{
	try {
		init();
	} catch(...) {
		glXDestroyContext(display_,ctx_);
		ctx_ = nullptr;
		throw;
	}
	glXMakeCurrent(display_,None,nullptr);
}

void GlContext::init() {
	withCurrent([&] {
		// enable alpha blending for RGBA textures; with the alpha channel
		// blended with ONE the destination keeps its alpha additively, so a
		// surface composited over transparency ends up with correct alpha
		glEnable(GL_BLEND);
		GlExt::instance().blendStandard();
	});
}

GlContext::~GlContext() {
	invalidate();
}

void GlContext::invalidate() {
	if( ctx_ == nullptr ) return;
	auto previous = glXGetCurrentContext();
	auto previousDrawable = glXGetCurrentDrawable();
	bool current = previous == ctx_;
	if( ! current ) {
		current = glXMakeCurrent(display_,window_,ctx_) != False;
	}
	if( current ) {
		glXMakeCurrent(display_,None,nullptr);
	}
	glXDestroyContext(display_,ctx_);
	if( previous != nullptr && previous != ctx_ ) {
		glXMakeCurrent(display_,previousDrawable,previous);
	}
	ctx_ = nullptr;
}

void GlContext::swapBuffers() {
	glXSwapBuffers(display_,window_);
}

}
