#include "Image.h"
#include <memory>

namespace pc {

Image::Image(std::unique_ptr<ImageImplBase> impl):
	impl(std::move(impl))
{}

Image::Image(Image &&) = default;
Image::~Image() = default;

Dimensions Image::dimensions() const { return impl->dimensions(); }
BytesPerPixel Image::bpp() const { return impl->bpp(); }

}
