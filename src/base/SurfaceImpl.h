#ifndef PORTABLE_CANVAS_SURFACE_IMPL_2026_12_09_H
#define PORTABLE_CANVAS_SURFACE_IMPL_2026_12_09_H

#include "Canvas.h"
#include "Image.h"

namespace pc {

// the platform-neutral face of a surface implementation: a backend builds it
// out of an offscreen texture and the framebuffer wrapping it, and paints it
// through the shared GL canvas code
class SurfaceImpl: public Canvas {
public:
	// the clip stack and the transform stack are protected in Canvas, and a
	// derived class reaches them only through its own type, so the Surface
	// facade opens them publicly here
	using Canvas::pushClip;
	using Canvas::popClip;
	using Canvas::pushTransform;
	using Canvas::popTransform;

	// the surface's own texture; the implementation owns it and the reference
	// stays valid as long as the implementation does. It must not be sampled
	// by a drawImage while the surface is the drawing target
	virtual Image const & image() const = 0;
};

} // namespace pc

#endif
