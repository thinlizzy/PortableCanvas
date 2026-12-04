#include "IconGridView.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Color.h"
#include "portablecanvas/Font.h"
#include "portablecanvas/Image.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"
#include "portablecanvas/widgets/ScrollView.h"

namespace pc {

IconGridView::IconGridView(Rect rect, IconGridViewParameters parameters):
	ScrollView(rect,parameters),
	grid_(parameters),
	selected_(std::nullopt),
	columns_(1)
{}

int IconGridView::pinnedTop() const {
	return grid_.headerHeight;
}

void IconGridView::paintWith(Canvas & canvas, Font const & font) const {
	ScrollView::paintWith(canvas,font);
	if( grid_.headerHeight > 0 ) {
		auto r = rect();
		auto vp = viewport();
		drawHeader(canvas,font,Rect{
			.leftTop = Point{.x = r.leftTop.x + 1 + grid_.padding,.y = r.leftTop.y + 1 + grid_.padding},
			.rightBottom = Point{.x = r.rightBottom.x - 4,.y = vp.leftTop.y}
		});
	}
}

std::vector<std::string> const & IconGridView::labels() const {
	return labels_;
}

std::optional<std::size_t> IconGridView::selection() const {
	return selected_;
}

void IconGridView::setLabels(std::vector<std::string> labels) {
	labels_ = std::move(labels);
	if( selected_ && *selected_ >= labels_.size() ) {
		selected_.reset();
	}
	auto vp = viewport();
	columns_ = std::max(1,(vp.rightBottom.x - vp.leftTop.x) / grid_.cellWidth);
	auto rows = (labels_.size() + columns_ - 1) / columns_;
	setContentHeight(std::ptrdiff_t(rows) * grid_.cellHeight);
}

void IconGridView::setSelected(std::optional<std::size_t> index) {
	if( index && *index >= labels_.size() ) {
		index.reset();
	}
	if( index == selected_ ) return;
	selected_ = index;
	if( selected_ ) {
		onSelect(*selected_);
	}
}

void IconGridView::paintContent(Canvas & canvas, Font const & font, Rect viewportRect) const {
	auto const off = scrollOffset();
	auto cellWidth = grid_.cellWidth;
	auto cellHeight = grid_.cellHeight;
	auto const & iconSize = grid_.iconSize;
	auto firstRow = std::max<std::ptrdiff_t>(0,off / cellHeight);
	auto lastRow = (off + (viewportRect.rightBottom.y - viewportRect.leftTop.y)) / cellHeight;
	auto rows = (labels_.size() + columns_ - 1) / columns_;
	auto metrics = font.metrics();
	for( auto row = firstRow; row <= lastRow && row < std::ptrdiff_t(rows); ++ row ) {
		for( int column = 0; column < columns_; ++ column ) {
			auto index = std::size_t(row) * columns_ + column;
			if( index >= labels_.size() ) break;
			auto cellTop = viewportRect.leftTop.y - int(off) + int(row) * cellHeight;
			auto cellLeft = viewportRect.leftTop.x + column * cellWidth;
			auto iconLeft = cellLeft + (cellWidth - iconSize) / 2;
			Rect iconRect{
				.leftTop = Point{.x = iconLeft,.y = cellTop + 6},
				.rightBottom = Point{.x = iconLeft + iconSize,.y = cellTop + 6 + iconSize}
			};
			if( grid_.slotColor ) {
				canvas.fillRect(iconRect,*grid_.slotColor);
			}
			if( auto * image = imageForIndex(index) ) {
				canvas.drawImage(iconRect,*image);
			}
			decorate(canvas,font,index,iconRect);
			// after decorate so the outline stays visible over whatever it painted
			if( selected_ && *selected_ == index ) {
				canvas.rectangle(iconRect,grid_.selectedColor);
			}
			auto const & label = labels_[index];
			auto textX = cellLeft + (cellWidth - font.measure(label)) / 2;
			canvas.textOut(Point{.x = textX,.y = iconRect.rightBottom.y + 4 + metrics.ascent},
				label,font,grid_.textColor);
		}
	}
}

std::size_t IconGridView::cellIndex(Point point) const {
	auto vp = viewport();
	auto column = (point.x - vp.leftTop.x) / grid_.cellWidth;
	if( column < 0 || column >= columns_ ) {
		return labels_.size();
	}
	auto position = contentY(point);
	if( position < 0 ) {
		return labels_.size();
	}
	return std::size_t(position / grid_.cellHeight) * columns_ + column;
}

std::optional<Rect> IconGridView::onMouseDown(MouseHits mouse, Point point) {
	if( ! contains(point) || ! mouse.leftClick() ) return std::nullopt;
	if( barHitTest(point) ) {
		return ScrollView::onMouseDown(mouse,point);
	}
	if( ! viewport().contains(point) ) return std::nullopt;
	auto index = cellIndex(point);
	if( index >= labels_.size() ) {
		return std::nullopt;
	}
	setSelected(index);
	onClickCell(index);
	return changed();
}

}
