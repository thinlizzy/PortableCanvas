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
};

} // namespace pc

#endif
