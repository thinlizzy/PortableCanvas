#ifndef PORTABLE_CANVAS_IMAGE_2026_01_01_H
#define PORTABLE_CANVAS_IMAGE_2026_01_01_H

#include <memory>
#include "Dimensions.h"
#include "ImageImplBase.h"
#include "ImageTypes.h"

namespace pc {

class Image {
public:
	std::unique_ptr<ImageImplBase> impl;

	Image(std::unique_ptr<ImageImplBase> impl);
	Image(Image &&);
	~Image();
	Dimensions dimensions() const;
	BytesPerPixel bpp() const;
};

}

#endif
