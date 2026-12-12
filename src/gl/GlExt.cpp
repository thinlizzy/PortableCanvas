#include "GlExt.h"
#include "src/gl/OpenGL.h"

#ifdef _WIN32
	#include <windows.h>
#else
	#include <GL/glx.h>
#endif

#include <cstdint>

namespace pc {

namespace {

void * platformGetProcAddress(char const * name) {
#ifdef _WIN32
	// wglGetProcAddress returns small integers, not null, when it fails
	auto proc = reinterpret_cast<intptr_t>(wglGetProcAddress(name));
	if( proc <= 3 ) {
		return nullptr;
	}
	return reinterpret_cast<void *>(proc);
#else
	return reinterpret_cast<void *>(glXGetProcAddressARB(reinterpret_cast<unsigned char const *>(name)));
#endif
}

template<typename Fn>
Fn loadFn(char const * name) {
	return reinterpret_cast<Fn>(platformGetProcAddress(name));
}

// GL 1.2's entry point; some drivers only export the EXT-suffixed name
template<typename Fn>
Fn loadFn(char const * core, char const * ext) {
	auto fn = loadFn<Fn>(core);
	if( fn == nullptr ) {
		fn = loadFn<Fn>(ext);
	}
	return fn;
}

}

GlExt::GlExt() {
	genFramebuffers_ = loadFn<GenFramebuffersFn>("glGenFramebuffers","glGenFramebuffersEXT");
	deleteFramebuffers_ = loadFn<DeleteFramebuffersFn>("glDeleteFramebuffers","glDeleteFramebuffersEXT");
	bindFramebuffer_ = loadFn<BindFramebufferFn>("glBindFramebuffer","glBindFramebufferEXT");
	framebufferTexture2D_ = loadFn<FramebufferTexture2DFn>("glFramebufferTexture2D","glFramebufferTexture2DEXT");
	checkFramebufferStatus_ = loadFn<CheckFramebufferStatusFn>("glCheckFramebufferStatus","glCheckFramebufferStatusEXT");
	blendFuncSeparate_ = loadFn<BlendFuncSeparateFn>("glBlendFuncSeparate","glBlendFuncSeparateEXT");
}

GlExt const & GlExt::instance() {
	static GlExt const self;
	return self;
}

bool GlExt::hasFramebuffers() const {
	return genFramebuffers_ != nullptr
		&& deleteFramebuffers_ != nullptr
		&& bindFramebuffer_ != nullptr
		&& framebufferTexture2D_ != nullptr
		&& checkFramebufferStatus_ != nullptr;
}

void GlExt::genFramebuffers(int n, unsigned * ids) const {
	if( genFramebuffers_ != nullptr ) {
		genFramebuffers_(n,ids);
	}
}

void GlExt::deleteFramebuffers(int n, unsigned const * ids) const {
	if( deleteFramebuffers_ != nullptr ) {
		deleteFramebuffers_(n,ids);
	}
}

void GlExt::bindFramebuffer(unsigned target, unsigned id) const {
	if( bindFramebuffer_ != nullptr ) {
		bindFramebuffer_(target,id);
	}
}

void GlExt::framebufferTexture2D(unsigned target, unsigned attachment, unsigned textarget, unsigned texture, int level) const {
	if( framebufferTexture2D_ != nullptr ) {
		framebufferTexture2D_(target,attachment,textarget,texture,level);
	}
}

unsigned GlExt::checkFramebufferStatus(unsigned target) const {
	if( checkFramebufferStatus_ == nullptr ) {
		return 0;
	}
	return checkFramebufferStatus_(target);
}

void GlExt::blendStandard() const {
	if( blendFuncSeparate_ != nullptr ) {
		blendFuncSeparate_(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
	} else {
		glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
	}
}

}
