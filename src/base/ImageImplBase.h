#ifndef PORTABLE_CANVAS_IMAGE_IMPL_BASE_2026_11_28_H
#define PORTABLE_CANVAS_IMAGE_IMPL_BASE_2026_11_28_H

#include "Dimensions.h"
#include "ImageTypes.h"

namespace pc {

// the platform-neutral face of an image implementation: the shared GL code
// draws images by binding the texture the backend uploaded, so the texture
// id must be a plain unsigned int, as OpenGL names them on every platform
class ImageImplBase {
public:
	virtual ~ImageImplBase() = default;

	virtual Dimensions dimensions() const = 0;
	virtual BytesPerPixel bpp() const = 0;
	virtual unsigned int textureId() const = 0;

	// true when the texture stores its content bottom-up, as an OpenGL
	// framebuffer renders it; drawImage flips those textures so they still
	// display upright. Uploaded images store their top row first and are
	// drawn without the flip
	virtual bool bottomUp() const { return false; }

	// true when the texture's colour channels are already multiplied by
	// their alpha, as they are after alpha blending composited them over
	// transparency; drawImage blends those without scaling the source by
	// its alpha a second time. Uploaded images carry straight alpha
	virtual bool premultiplied() const { return false; }
};

} // namespace pc

#endif
