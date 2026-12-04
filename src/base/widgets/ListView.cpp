#include "ListView.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Font.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"
#include "portablecanvas/widgets/ScrollView.h"

namespace pc {

ListView::ListView(Rect rect, ScrollViewParameters parameters):
	ScrollView(rect,parameters),
	numLines_(0),
	selected_(std::nullopt)
{}

int ListView::pinnedTop() const {
	return headerHeight;
}

void ListView::paintContent(Canvas & canvas, Font const & font, Rect viewportRect) const {
	auto const off = scrollOffset();
	int top = viewportRect.leftTop.y;
	int bottom = viewportRect.rightBottom.y;
	auto first = std::max<std::size_t>(0,std::size_t(off / rowHeight));
	for( std::size_t i = first;; ++ i ) {
		if( i >= numLines_ ) break;
		auto rowTop = top - int(off) + int(i) * rowHeight;
		if( rowTop >= bottom ) break;
		Rect rowRect{
			.leftTop = Point{.x = viewportRect.leftTop.x,.y = rowTop},
			.rightBottom = Point{.x = viewportRect.rightBottom.x,.y = rowTop + rowHeight}
		};
		drawRow(canvas,font,RowInfo{
			.rect = rowRect,.selected = selected_ && *selected_ == i},i);
	}
}

void ListView::ensureVisible(std::size_t index) {
	auto vp = viewport();
	auto rowTop = std::ptrdiff_t(index) * rowHeight;
	auto rowBottom = rowTop + rowHeight;
	auto vpHeight = std::ptrdiff_t(vp.rightBottom.y - vp.leftTop.y);
	if( rowTop < scrollOffset() ) {
		setScrollOffset(rowTop);
	} else if( rowBottom > scrollOffset() + vpHeight ) {
		setScrollOffset(rowBottom - vpHeight);
	}
}

void ListView::setLines(std::size_t count) {
	numLines_ = count;
	if( selected_ && *selected_ >= numLines_ ) {
		selected_.reset();
	}
	setContentHeight(std::ptrdiff_t(numLines_) * rowHeight);
}

std::size_t ListView::numLines() const {
	return numLines_;
}

void ListView::setSelected(std::optional<std::size_t> index) {
	if( index && *index >= numLines_ ) {
		index.reset();
	}
	if( index == selected_ ) return;
	selected_ = index;
	if( selected_ ) {
		onSelectionChanged(*selected_);
	}
}

std::optional<std::size_t> ListView::selection() const {
	return selected_;
}

Rect ListView::headerRect() const {
	auto vp = viewport();
	auto r = rect();
	return Rect{
		.leftTop = vp.leftTop,
		.rightBottom = Point{.x = r.rightBottom.x - 4,.y = vp.leftTop.y + headerHeight}
	};
}

void ListView::paintWith(Canvas & canvas, Font const & font) const {
	ScrollView::paintWith(canvas,font);
	if( headerHeight > 0 ) {
		drawHeader(canvas,font,headerRect());
	}
}

std::optional<Rect> ListView::onMouseDown(MouseHits mouse, Point point) {
	if( ! contains(point) || ! mouse.leftClick() ) return std::nullopt;
	if( barHitTest(point) ) {
		return ScrollView::onMouseDown(mouse,point);
	}
	if( ! viewport().contains(point) ) return std::nullopt;
	auto position = contentY(point);
	if( position < 0 ) {
		setSelected(std::nullopt);
		return changed();
	}
	auto index = std::size_t(position / rowHeight);
	if( index >= numLines_ ) {
		setSelected(std::nullopt);
		return changed();
	}
	setSelected(index);
	onActivate(index);
	return changed();
}

std::optional<Rect> ListView::onKeyDown(Key key, KeyModifiers modifiers) {
	if( numLines_ == 0 ) return std::nullopt;
	std::size_t index = selected_ ? *selected_ : numLines_;
	switch( key ) {
		case Key::down:
			index = selected_ ? std::min(*selected_ + 1,numLines_ - 1) : 0;
			break;
		case Key::up:
			index = selected_ ? (*selected_ == 0 ? 0 : *selected_ - 1) : numLines_ - 1;
			break;
		case Key::enter:
		case Key::numpadEnter:
			if( ! selected_ ) return std::nullopt;
			onActivate(*selected_);
			return std::nullopt;
		default:
			return std::nullopt;
	}
	setSelected(index);
	ensureVisible(index);
	return changed();
}

}