#include "Canvas.h"

namespace pc {

Canvas::~Canvas() = default;

Canvas::Clip::Clip(Canvas & canvas): canvas(&canvas) {}

Canvas::Clip::Clip(Canvas::Clip && other) noexcept: canvas(other.canvas) {
	other.canvas = nullptr;
}

Canvas::Clip & Canvas::Clip::operator=(Canvas::Clip && other) noexcept {
	if( canvas ) {
		canvas->popClip();
	}
	canvas = other.canvas;
	other.canvas = nullptr;
	return *this;
}

Canvas::Clip::~Clip() {
	if( canvas ) {
		canvas->popClip();
	}
}

Canvas::Transform::Transform(Canvas & canvas): canvas(&canvas) {}

Canvas::Transform::Transform(Canvas::Transform && other) noexcept: canvas(other.canvas) {
	other.canvas = nullptr;
}

Canvas::Transform & Canvas::Transform::operator=(Canvas::Transform && other) noexcept {
	if( canvas ) {
		canvas->popTransform();
	}
	canvas = other.canvas;
	other.canvas = nullptr;
	return *this;
}

Canvas::Transform::~Transform() {
	if( canvas ) {
		canvas->popTransform();
	}
}

Canvas::Clip Canvas::clip(Rect rect) {
	pushClip(rect);
	return Clip(*this);
}

Canvas::Transform Canvas::rotate(Point pivot, double degrees) {
	pushTransform(pivot,degrees);
	return Transform(*this);
}

}
