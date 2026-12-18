#include "Surface.h"
#include "SurfaceImpl.h"
#include <utility>

namespace pc {

Surface::Surface(std::unique_ptr<SurfaceImpl> impl): impl(std::move(impl)) {}
Surface::Surface(Surface &&) noexcept = default;
Surface::~Surface() = default;

Image const & Surface::image() const { return impl->image(); }

Canvas & Surface::textOut(Point p, std::string_view text, Color color) {
	impl->textOut(p,text,color);
	return *this;
}

Canvas & Surface::textOut(Point p, std::string_view text, Font const & font, Color color) {
	impl->textOut(p,text,font,color);
	return *this;
}

Canvas & Surface::line(Point p1, Point p2, Color color) {
	impl->line(p1,p2,color);
	return *this;
}

Canvas & Surface::rectangle(Rect rect, Color color) {
	impl->rectangle(rect,color);
	return *this;
}

Canvas & Surface::fillRect(Rect rect, Color color) {
	impl->fillRect(rect,color);
	return *this;
}

Canvas & Surface::roundRect(Rect rect, Color color, int radius) {
	impl->roundRect(rect,color,radius);
	return *this;
}

Canvas & Surface::drawImage(Point p, Image const & image) {
	impl->drawImage(p,image);
	return *this;
}

Canvas & Surface::drawImage(Rect rect, Image const & image) {
	impl->drawImage(rect,image);
	return *this;
}

Canvas & Surface::drawImage(Point p, int scale, Image const & image) {
	impl->drawImage(p,scale,image);
	return *this;
}

Canvas & Surface::drawImage(Point p, float scale, Image const & image) {
	impl->drawImage(p,scale,image);
	return *this;
}

void Surface::pushClip(Rect rect) { impl->pushClip(rect); }
void Surface::popClip() { impl->popClip(); }
void Surface::pushTransform(Point pivot, double degrees) { impl->pushTransform(pivot,degrees); }
void Surface::popTransform() { impl->popTransform(); }

} // namespace pc
