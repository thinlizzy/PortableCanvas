#ifndef PORTABLE_CANVAS_GLEXT_2026_11_02_H
#define PORTABLE_CANVAS_GLEXT_2026_11_02_H

namespace pc {

// GL entry points newer than the headers this library compiles against (the
// Windows SDK ships only GL 1.1) must be loaded from the driver at runtime,
// which only works while an OpenGL context is current. The first call to
// instance() must therefore happen with a current context; it caches the
// pointers for the process.
class GlExt {
	public:
	GlExt(GlExt const &) = delete;
	GlExt & operator=(GlExt const &) = delete;

	static GlExt const & instance();

	// true when every framebuffer object entry point was found
	bool hasFramebuffers() const;

	// framebuffer object entry points, no-ops when unavailable
	void genFramebuffers(int n, unsigned * ids) const;
	void deleteFramebuffers(int n, unsigned const * ids) const;
	void bindFramebuffer(unsigned target, unsigned id) const;
	void framebufferTexture2D(unsigned target, unsigned attachment, unsigned textarget, unsigned texture, int level) const;
	unsigned checkFramebufferStatus(unsigned target) const;

	// sets the library's standard alpha blending: colour composited with the
	// source alpha, destination alpha shrinking only by the fraction the
	// source covers, so alpha accumulates additively and content composited
	// over transparency keeps correct straight alpha
	void blendStandard() const;

	static constexpr unsigned kFramebuffer = 0x8D40;
	static constexpr unsigned kColorAttachment0 = 0x8CE0;
	static constexpr unsigned kFramebufferComplete = 0x8CD5;
	static constexpr unsigned kFramebufferBinding = 0x8CA6;

	private:
	GlExt();

	using GenFramebuffersFn = void (*)(int,unsigned *);
	using DeleteFramebuffersFn = void (*)(int,unsigned const *);
	using BindFramebufferFn = void (*)(unsigned,unsigned);
	using FramebufferTexture2DFn = void (*)(unsigned,unsigned,unsigned,unsigned,int);
	using CheckFramebufferStatusFn = unsigned (*)(unsigned);
	using BlendFuncSeparateFn = void (*)(unsigned,unsigned,unsigned,unsigned);

	GenFramebuffersFn genFramebuffers_ = nullptr;
	DeleteFramebuffersFn deleteFramebuffers_ = nullptr;
	BindFramebufferFn bindFramebuffer_ = nullptr;
	FramebufferTexture2DFn framebufferTexture2D_ = nullptr;
	CheckFramebufferStatusFn checkFramebufferStatus_ = nullptr;
	BlendFuncSeparateFn blendFuncSeparate_ = nullptr;
};

}

#endif
