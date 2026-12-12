#include "ScrollView.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Color.h"
#include "portablecanvas/Font.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"
#include "portablecanvas/widgets/ScrollBar.h"

namespace pc {

ScrollView::ScrollView(Rect rect, ScrollViewParameters parameters):
	Widget(rect),
	parameters_(parameters),
	bar_(parameters.bar),
	offset_(0),
	content_(0),
	sticky_(true)
{
	bar_.onScroll = [this](std::ptrdiff_t delta) {
		setScrollOffset(offset_ + delta);
	};
}

ScrollViewParameters & ScrollView::parameters() {
	return parameters_;
}

ScrollViewParameters const & ScrollView::parameters() const {
	return parameters_;
}

bool ScrollView::barHitTest(Point point) const {
	return bar_.hitTest(point,barState());
}

ScrollBarState ScrollView::barState() const {
	auto r = rect();
	auto vp = viewport();
	return ScrollBarState{
		.track = Rect{
			.leftTop = Point{.x = r.rightBottom.x - parameters_.bar.width - 4,.y = vp.leftTop.y},
			.rightBottom = Point{.x = r.rightBottom.x - 4,.y = vp.rightBottom.y}
		},
		.content = content_,
		.view = std::ptrdiff_t(vp.rightBottom.y - vp.leftTop.y),
		.offset = offset_
	};
}

int ScrollView::pinnedTop() const {
	return 0;
}

std::ptrdiff_t ScrollView::contentY(Point point) const {
	return offset_ + (point.y - viewport().leftTop.y);
}

void ScrollView::didScroll() {}

std::ptrdiff_t ScrollView::contentHeight() const {
	return std::max<std::ptrdiff_t>(0,content_);
}

std::ptrdiff_t ScrollView::scrollOffset() const {
	return offset_;
}

bool ScrollView::atBottom() const {
	return offset_ >= maxOffset();
}

bool ScrollView::sticksToBottom() const {
	return sticky_;
}

void ScrollView::setSticksToBottom(bool sticky) {
	sticky_ = sticky;
}


Rect ScrollView::viewport() const {
	auto r = rect();
	int inset = 1 + parameters_.padding;
	int barStrip = parameters_.bar.width + 4;
	return Rect{
		.leftTop = Point{.x = r.leftTop.x + inset,.y = r.leftTop.y + inset + pinnedTop()},
		.rightBottom = Point{.x = r.rightBottom.x - inset - barStrip,.y = r.rightBottom.y - inset}
	};
}

std::ptrdiff_t ScrollView::maxOffset() const {
	auto vp = viewport();
	auto height = std::ptrdiff_t(vp.rightBottom.y - vp.leftTop.y);
	return content_ > height ? content_ - height : 0;
}

void ScrollView::setContentHeight(std::ptrdiff_t content) {
	content_ = std::max<std::ptrdiff_t>(0,content);
	if( sticky_ ) {
		setScrollOffset(maxOffset());
	} else {
		setScrollOffset(offset_);
	}
}

void ScrollView::setScrollOffset(std::ptrdiff_t offset) {
	offset_ = std::clamp(offset,std::ptrdiff_t(0),maxOffset());
	sticky_ = offset_ >= maxOffset();
	didScroll();
}

void ScrollView::scrollToBottom() {
	sticky_ = true;
	offset_ = maxOffset();
	didScroll();
}

void ScrollView::paintWith(Canvas & canvas, Font const & font) const {
	auto r = rect();
	canvas.fillRect(r,parameters_.fillColor);
	canvas.rectangle(r,parameters_.borderColor);

	auto vp = viewport();
	auto const state = barState();
	{
		auto clip = canvas.clip(vp);
		paintContent(canvas,font,vp);
	}
	bar_.paint(canvas,state);
}

std::optional<Rect> ScrollView::onMouseWheel(int lines, Point point) {
	if( ! contains(point) || lines == 0 ) return std::nullopt;
	setScrollOffset(offset_ + lines * parameters_.wheelPixels);
	return changed();
}

std::optional<Rect> ScrollView::onMouseDown(MouseHits mouse, Point point) {
	if( ! contains(point) ) return std::nullopt;
	auto const state = barState();
	if( bar_.hitTest(point,state) ) {
		return bar_.onMouseDown(mouse,point,state);
	}
	return std::nullopt;
}

std::optional<Rect> ScrollView::onMouseMove(MouseHits mouse, Point point) {
	return bar_.onMouseMove(mouse,point,barState());
}

std::optional<Rect> ScrollView::onMouseUp(MouseHits mouse, Point point) {
	return bar_.onMouseUp(mouse,point);
}

}