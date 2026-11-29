#include "TextArea.h"

#include <algorithm>
#include <cstddef>
#include <utility>
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Color.h"
#include "portablecanvas/Font.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/TextLayout.h"
#include "Widget.h"

namespace pc {

TextArea::TextArea(TextAreaParameters parameters):
	parameters_(std::move(parameters))
{
	Widget::setRect(parameters_.rect);
}

void TextArea::setRect(Rect rect) {
	parameters_.rect = rect;
	Widget::setRect(rect);
}

void TextArea::appendLine(std::string text, std::optional<Color> color) {
	lines_.push_back({std::move(text),color});
	while( maxLines_ != 0 && lines_.size() > maxLines_ ) {
		lines_.erase(lines_.begin());
	}
}

void TextArea::setLines(std::vector<std::string> lines) {
	lines_.clear();
	for( auto && text : lines ) {
		lines_.push_back({std::move(text),std::nullopt});
	}
	scroll_ = std::size_t(-1);
}

void TextArea::clear() {
	lines_.clear();
	scroll_ = std::size_t(-1);
}

std::vector<std::pair<std::string,Color>> TextArea::wrapped(Font const & font, int width) const {
	std::vector<std::pair<std::string,Color>> display;
	for( auto && line : lines_ ) {
		auto color = line.color.value_or(parameters_.textColor);
		if( ! parameters_.wordWrap || width <= 0 ) {
			display.push_back({line.text,color});
			continue;
		}
		for( auto && text : wrapText(font,line.text,width) ) {
			display.push_back({std::move(text),color});
		}
	}
	return display;
}

void TextArea::paintWith(Canvas & canvas, Font const & font) const {
	auto rect = this->rect();
	canvas.fillRect(rect,parameters_.fillColor);
	canvas.rectangle(rect,parameters_.borderColor);

	auto metrics = font.metrics();
	int lineHeight = metrics.lineHeight;
	Rect inner{
		.leftTop = Point{.x = rect.leftTop.x + 6,.y = rect.leftTop.y + 4},
		.rightBottom = Point{.x = rect.rightBottom.x - 7,.y = rect.rightBottom.y - 5}
	};
	if( parameters_.verticalScroll ) {
		inner.rightBottom.x -= 10;
	}

	auto display = wrapped(font,inner.rightBottom.x - inner.leftTop.x);
	contentLines_ = display.size();
	viewLines_ = std::max(1,(inner.rightBottom.y - inner.leftTop.y) / std::max(1,lineHeight));

	// without scrolling the view always sticks to the newest lines
	std::size_t last = maxScroll();
	std::size_t first = parameters_.verticalScroll ? std::min(scroll_,last) : last;
	std::size_t visible = std::min(viewLines_,contentLines_ - first);

	int block = int(visible) * lineHeight;
	int top = parameters_.alignBottom ? inner.rightBottom.y - block : inner.leftTop.y;

		{
			auto clip = canvas.clip(inner);
			for( std::size_t i = 0; i < visible; ++i ) {
				auto && [text,color] = display[first + i];
				canvas.textOut(Point{.x = inner.leftTop.x,.y = top + metrics.ascent + int(i) * lineHeight},
					text,font,color);
			}
	}

	trackTop_ = inner.leftTop.y;
	trackHeight_ = inner.rightBottom.y - inner.leftTop.y;
	thumb_ = Rect{.leftTop = Point{.x = 0,.y = 0},.rightBottom = Point{.x = 0,.y = -1}};
	if( parameters_.verticalScroll && last != 0 ) {
		int thumbHeight = std::max(12,trackHeight_ * int(viewLines_) / int(contentLines_));
		int travel = std::max(1,trackHeight_ - thumbHeight);
		int y = trackTop_ + int(first) * travel / int(last);
		thumb_ = Rect{
			.leftTop = Point{.x = rect.rightBottom.x - 15,.y = y},
			.rightBottom = Point{.x = rect.rightBottom.x - 9,.y = y + thumbHeight}
		};
		canvas.fillRect(thumb_,parameters_.scrollbarColor);
	}
}

std::optional<Rect> TextArea::onMouseWheel(int lines, Point point) {
	if( ! parameters_.verticalScroll || lines == 0 || ! contains(point) ) return std::nullopt;
	std::size_t last = maxScroll();
	if( last == 0 ) return std::nullopt;
	int moved = int(firstVisible()) - lines * kWheelLines;
	if( moved < 0 ) {
		moved = 0;
	}
	if( std::size_t(moved) >= last ) {
		scroll_ = std::size_t(-1);
	} else {
		scroll_ = std::size_t(moved);
	}
	return changed();
}

std::optional<Rect> TextArea::onMouseDown(MouseHits mouse, Point point) {
	if( parameters_.verticalScroll && mouse.leftClick() && thumb_.contains(point) ) {
		draggingThumb_ = true;
		lastDragY_ = point.y;
	}
	return std::nullopt;
}

std::optional<Rect> TextArea::onMouseMove(MouseHits mouse, Point point) {
	if( ! draggingThumb_ ) return std::nullopt;
	int track = std::max(1,trackHeight_);
	int movedLines = (point.y - lastDragY_) * int(contentLines_) / track;
	lastDragY_ = point.y;
	if( movedLines == 0 ) return std::nullopt;

	std::size_t last = maxScroll();
	int moved = int(firstVisible()) + movedLines;
	if( moved < 0 ) {
		moved = 0;
	}
	if( std::size_t(moved) >= last ) {
		scroll_ = std::size_t(-1);
	} else {
		scroll_ = std::size_t(moved);
	}
	return changed();
}

std::optional<Rect> TextArea::onMouseUp(MouseHits mouse, Point point) {
	draggingThumb_ = false;
	return std::nullopt;
}

}
