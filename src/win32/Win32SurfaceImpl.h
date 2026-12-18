#ifndef PORTABLE_CANVAS_WIN32_SURFACE_IMPL_2026_12_09_H
#define PORTABLE_CANVAS_WIN32_SURFACE_IMPL_2026_12_09_H

#include "GlContext.h"
#include "src/base/CallBeforeExit.h"
#include "src/base/ImageImplBase.h"
#include "src/base/SurfaceImpl.h"
#include "src/gl/CanvasImpl.h"
#include <memory>

namespace pc {

// the Win32 offscreen target: an RGBA texture attached to a framebuffer
// object. Every drawing operation binds the framebuffer, retargets the
// viewport and the projection to the surface size and restores the previous
// state afterwards, so painting a surface is safe even in the middle of a
// window paint
class Win32SurfaceImpl: public SurfaceImpl {
	// a non-owning view of the surface's own texture as an Image
	class TextureView: public ImageImplBase {
		Win32SurfaceImpl & owner;
	public:
		explicit TextureView(Win32SurfaceImpl & owner): owner(owner) {}
		Dimensions dimensions() const override;
		BytesPerPixel bpp() const override { return 4; }
		unsigned int textureId() const override;
		bool bottomUp() const override { return true; }
		bool premultiplied() const override { return true; }
	};

	// the shared GL drawing code with the window-only parts made inert
	class SurfaceCanvas: public CanvasImpl {
	public:
		SurfaceCanvas(): CanvasImpl(Offscreen{}) {}
	protected:
		void swapBuffers() override;
		void bitmapTextOut(Point p, std::string_view text, Color color) override;
	};

	std::shared_ptr<GlContext> gl;
	Dimensions dimensions_;
	unsigned int texture = 0;
	unsigned int fbo = 0;
	unsigned int previousFbo = 0;
	SurfaceCanvas drawing;
	Image face;

	void bind();
	void unbind();

	// runs one drawing operation with the surface bound, whatever context
	// and target were current before being restored afterwards
	template<typename F>
	void paint(F && f) {
		gl->withCurrent([&] {
			bind();
			auto guard = CallBeforeExit([&] { unbind(); });
			f();
		});
	}

public:
	Win32SurfaceImpl(std::shared_ptr<GlContext> gl, Dimensions dimensions);
	~Win32SurfaceImpl() noexcept override;

	Image const & image() const override { return face; }

	Canvas & textOut(Point p, std::string_view text, Color color) override;
	Canvas & textOut(Point p, std::string_view text, Font const & font, Color color) override;
	Canvas & line(Point p1, Point p2, Color color) override;
	Canvas & rectangle(Rect rect, Color color) override;
	Canvas & fillRect(Rect rect, Color color) override;
	Canvas & roundRect(Rect rect, Color color, int radius) override;
	Canvas & drawImage(Point p, Image const & image) override;
	Canvas & drawImage(Rect rect, Image const & image) override;
	Canvas & drawImage(Point p, int scale, Image const & image) override;
	Canvas & drawImage(Point p, float scale, Image const & image) override;
	void pushClip(Rect rect) override;
	void popClip() override;
	void pushTransform(Point pivot, double degrees) override;
	void popTransform() override;
};

} // namespace pc

#endif
