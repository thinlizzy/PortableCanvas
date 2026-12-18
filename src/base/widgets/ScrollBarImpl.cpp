#include "ScrollBarImpl.h"

#include <algorithm>
#include <cstddef>
#include <utility>
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Color.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"

namespace pc {

namespace {

constexpr int kMinThumb = 14;

}

ScrollBarImpl::ScrollBarImpl(ScrollBarParameters parameters, std::function<void(std::ptrdiff_t)> & onScroll):
	parameters_(std::move(parameters)),
	onScroll_(onScroll)
{}

std::ptrdiff_t ScrollBarImpl::maxOffset(ScrollBarState const & state) const {
	return state.content > state.view ? state.content - state.view : 0;
}

bool ScrollBarImpl::visible(ScrollBarState const & state) const {
	return state.track.valid() && state.content > state.view;
}

std::pair<std::ptrdiff_t,std::ptrdiff_t> ScrollBarImpl::thumbMetrics(ScrollBarState const & state) const {
	auto length = trackLength(state.track);
	auto thumbLength = std::max<std::ptrdiff_t>(kMinThumb,length * state.view / state.content);
	auto travel = std::max<std::ptrdiff_t>(1,length - thumbLength);
	return { state.offset * travel / maxOffset(state),thumbLength };
}

bool ScrollBarImpl::hitTest(Point point, ScrollBarState const & state) const {
	return visible(state) && (thumb(state).contains(point) || state.track.contains(point));
}

void ScrollBarImpl::paint(Canvas & canvas, ScrollBarState const & state) const {
	if( ! visible(state) ) return;
	canvas.fillRect(state.track,parameters_.trackColor);
	canvas.fillRect(thumb(state),parameters_.thumbColor);
}

std::optional<Rect> ScrollBarImpl::onMouseDown(MouseHits mouse, Point point, ScrollBarState const & state) {
	if( ! mouse.leftClick() || ! visible(state) ) return std::nullopt;
	if( thumb(state).contains(point) ) {
		dragging_ = true;
		dragPos_ = dragCoord(point);
		return std::nullopt;
	}
	if( ! state.track.contains(point) ) return std::nullopt;
	auto travel = std::max<std::ptrdiff_t>(1,state.view - 1);
	auto page = std::ptrdiff_t(parameters_.pageStep * travel);
	if( dragCoord(point) < dragCoord(thumb(state).leftTop) ) {
		page = -page;
	}
	onScroll_(page);
	return Rect{};
}

std::optional<Rect> ScrollBarImpl::onMouseMove(MouseHits mouse, Point point, ScrollBarState const & state) {
	if( ! dragging_ ) return std::nullopt;
	auto length = std::max<std::ptrdiff_t>(1,trackLength(state.track));
	auto coord = dragCoord(point);
	auto delta = std::ptrdiff_t(coord - dragPos_) * state.content / std::max<std::ptrdiff_t>(1,length - kMinThumb);
	dragPos_ = coord;
	if( delta != 0 ) {
		onScroll_(delta);
	}
	return delta != 0 ? std::optional<Rect>(Rect{}) : std::nullopt;
}

std::optional<Rect> ScrollBarImpl::onMouseUp(MouseHits, Point) {
	dragging_ = false;
	return std::nullopt;
}

// VerticalScrollBarImpl //

VerticalScrollBarImpl::VerticalScrollBarImpl(ScrollBarParameters parameters, std::function<void(std::ptrdiff_t)> & onScroll):
	ScrollBarImpl(std::move(parameters),onScroll)
{}

std::ptrdiff_t VerticalScrollBarImpl::trackLength(Rect const & track) const {
	return std::ptrdiff_t(track.rightBottom.y - track.leftTop.y);
}

int VerticalScrollBarImpl::dragCoord(Point point) const {
	return point.y;
}

Rect VerticalScrollBarImpl::thumb(ScrollBarState const & state) const {
	auto [pos,thumbLength] = thumbMetrics(state);
	auto y = state.track.leftTop.y + int(pos);
	return Rect{
		.leftTop = Point{.x = state.track.rightBottom.x - parameters_.width,.y = y},
		.rightBottom = Point{.x = state.track.rightBottom.x,.y = y + int(thumbLength)}
	};
}

// HorizontalScrollBarImpl //

HorizontalScrollBarImpl::HorizontalScrollBarImpl(ScrollBarParameters parameters, std::function<void(std::ptrdiff_t)> & onScroll):
	ScrollBarImpl(std::move(parameters),onScroll)
{}

std::ptrdiff_t HorizontalScrollBarImpl::trackLength(Rect const & track) const {
	return std::ptrdiff_t(track.rightBottom.x - track.leftTop.x);
}

int HorizontalScrollBarImpl::dragCoord(Point point) const {
	return point.x;
}

Rect HorizontalScrollBarImpl::thumb(ScrollBarState const & state) const {
	auto [pos,thumbLength] = thumbMetrics(state);
	auto x = state.track.leftTop.x + int(pos);
	return Rect{
		.leftTop = Point{.x = x,.y = state.track.leftTop.y},
		.rightBottom = Point{.x = x + int(thumbLength),.y = state.track.rightBottom.y}
	};
}

}