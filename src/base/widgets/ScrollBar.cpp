#include "ScrollBar.h"

#include <memory>
#include <utility>
#include "ScrollBarImpl.h"
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"

namespace pc {

ScrollBar::ScrollBar(ScrollBarParameters parameters):
	impl_(parameters.horizontal
		? std::unique_ptr<ScrollBarImpl>(new HorizontalScrollBarImpl(parameters,onScroll))
		: std::unique_ptr<ScrollBarImpl>(new VerticalScrollBarImpl(parameters,onScroll)))
{}

ScrollBar::~ScrollBar() = default;

bool ScrollBar::hitTest(Point point, ScrollBarState const & state) const {
	return impl_->hitTest(point,state);
}

void ScrollBar::paint(Canvas & canvas, ScrollBarState const & state) const {
	impl_->paint(canvas,state);
}

std::optional<Rect> ScrollBar::onMouseDown(MouseHits mouse, Point point, ScrollBarState const & state) {
	return impl_->onMouseDown(mouse,point,state);
}

std::optional<Rect> ScrollBar::onMouseMove(MouseHits mouse, Point point, ScrollBarState const & state) {
	return impl_->onMouseMove(mouse,point,state);
}

std::optional<Rect> ScrollBar::onMouseUp(MouseHits mouse, Point point) {
	return impl_->onMouseUp(mouse,point);
}

}
