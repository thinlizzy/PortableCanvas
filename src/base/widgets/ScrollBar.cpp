#include "ScrollBar.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Color.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"

namespace pc {

namespace {

constexpr int kMinThumb = 14;

}

ScrollBar::ScrollBar(ScrollBarParameters parameters):
	parameters_(parameters)
{}

std::ptrdiff_t ScrollBar::maxOffset(ScrollBarState const & state) const {
	return state.content > state.view ? state.content - state.view : 0;
}

bool ScrollBar::visible(ScrollBarState const & state) const {
	return state.track.valid() && state.content > state.view;
}

Rect ScrollBar::thumb(ScrollBarState const & state) const {
	int trackHeight = state.track.rightBottom.y - state.track.leftTop.y;
	int thumbHeight = std::max(kMinThumb,int(trackHeight * state.view / state.content));
	auto travel = std::max(1,trackHeight - thumbHeight);
	auto y = state.track.leftTop.y + int(state.offset * travel / maxOffset(state));
	return Rect{
		.leftTop = Point{.x = state.track.rightBottom.x - parameters_.width,.y = y},
		.rightBottom = Point{.x = state.track.rightBottom.x,.y = y + thumbHeight}
	};
}

bool ScrollBar::hitTest(Point point, ScrollBarState const & state) const {
	return visible(state) && (thumb(state).contains(point) || state.track.contains(point));
}

void ScrollBar::paint(Canvas & canvas, ScrollBarState const & state) const {
	if( ! visible(state) ) return;
	canvas.fillRect(state.track,parameters_.trackColor);
	canvas.fillRect(thumb(state),parameters_.thumbColor);
}

std::optional<Rect> ScrollBar::onMouseDown(MouseHits mouse, Point point, ScrollBarState const & state) {
	if( ! mouse.leftClick() || ! visible(state) ) return std::nullopt;
	if( thumb(state).contains(point) ) {
		dragging_ = true;
		dragY_ = point.y;
		return std::nullopt;
	}
	if( ! state.track.contains(point) ) return std::nullopt;
	auto travel = std::max<std::ptrdiff_t>(1,state.view - 1);
	auto page = std::ptrdiff_t(parameters_.pageStep * travel);
	if( point.y < thumb(state).leftTop.y ) {
		page = -page;
	}
	onScroll(page);
	return Rect{};
}

std::optional<Rect> ScrollBar::onMouseMove(MouseHits mouse, Point point, ScrollBarState const & state) {
	if( ! dragging_ ) return std::nullopt;
	int trackHeight = std::max(1,state.track.rightBottom.y - state.track.leftTop.y);
	auto delta = std::ptrdiff_t(point.y - dragY_) * state.content / std::max(1,trackHeight - kMinThumb);
	dragY_ = point.y;
	if( delta != 0 ) {
		onScroll(delta);
	}
	return delta != 0 ? std::optional<Rect>(Rect{}) : std::nullopt;
}

std::optional<Rect> ScrollBar::onMouseUp(MouseHits, Point) {
	dragging_ = false;
	return std::nullopt;
}

}
