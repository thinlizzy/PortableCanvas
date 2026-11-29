#include "Canvas.h"

namespace pc {

Canvas::~Canvas() = default;

Canvas::Clip::Clip(Canvas::Clip && other) noexcept : canvas(other.canvas) {
	other.canvas = nullptr;
}

Canvas::Clip & Canvas::Clip::operator=(Canvas::Clip &&other) noexcept {
	if( canvas != nullptr ) {
		canvas->popClip();
	}
	canvas = other.canvas;
	other.canvas = nullptr;
	return *this;
}

Canvas::Clip::~Clip() {
	if( canvas != nullptr ) {
		canvas->popClip();
	}
}

}
