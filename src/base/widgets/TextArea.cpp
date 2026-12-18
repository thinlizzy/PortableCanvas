#include "TextArea.h"

#include <algorithm>
#include <cstddef>
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Color.h"
#include "portablecanvas/Font.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/TextLayout.h"
#include "Widget.h"

namespace pc {

TextArea::TextArea(Rect rect, TextAreaParameters parameters):
	Widget(rect),
	parameters_(std::move(parameters)),
	bar_(ScrollBarParameters{
		.thumbColor = this->parameters_.scrollbarColor,
		.trackColor = this->parameters_.fillColor,
		.width = 6})
{
	bar_.onScroll = [this](std::ptrdiff_t lines) {
		applyLineScroll(int(firstVisible()) + int(lines));
	};
}

ScrollBarState TextArea::barState() const {
	auto rect = this->rect();
	return ScrollBarState{
		.track = Rect{
			.leftTop = Point{.x = rect.rightBottom.x - 15,.y = rect.leftTop.y + 4},
			.rightBottom = Point{.x = rect.rightBottom.x - 9,.y = rect.rightBottom.y - 5}
		},
		.content = std::ptrdiff_t(contentLines_),
		.view = std::ptrdiff_t(viewLines_),
		.offset = std::ptrdiff_t(firstVisible())
	};
}

void TextArea::appendLine(std::string text, std::optional<Color> color) {
	lines_.push_back({std::move(text),color});
	while( maxLines != 0 && lines_.size() > maxLines ) {
		lines_.erase(lines_.begin());
	}
}

std::string TextArea::lastLineText() const {
	return lines_.empty() ? std::string() : lines_.back().text;
}

std::optional<Color> TextArea::lastLineColor() const {
	return lines_.empty() ? std::nullopt : lines_.back().color;
}

void TextArea::setLastLine(std::string text, std::optional<Color> color) {
	if( lines_.empty() ) return;
	lines_.back() = {std::move(text),color};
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

void TextArea::applyLineScroll(int moved) {
	std::size_t last = maxScroll();
	if( moved < 0 ) {
		moved = 0;
	}
	scroll_ = std::size_t(moved) >= last ? std::size_t(-1) : std::size_t(moved);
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

	auto block = int(visible) * lineHeight;
	int top = parameters_.alignBottom ? inner.rightBottom.y - block : inner.leftTop.y;

	{
		auto clip = canvas.clip(inner);
		for( std::size_t i = 0; i < visible; ++i ) {
			auto && [text,color] = display[first + i];
			canvas.textOut(Point{.x = inner.leftTop.x,.y = top + metrics.ascent + int(i) * lineHeight},
				text,font,color);
		}
	}

	if( parameters_.verticalScroll ) {
		bar_.paint(canvas,barState());
	}
}

std::optional<Rect> TextArea::onMouseWheel(int lines, Point point) {
	if( ! parameters_.verticalScroll || lines == 0 || ! contains(point) ) return std::nullopt;
	if( maxScroll() == 0 ) return std::nullopt;
	applyLineScroll(int(firstVisible()) - lines * kWheelLines);
	return changed();
}

std::optional<Rect> TextArea::onMouseDown(MouseHits mouse, Point point) {
	if( parameters_.verticalScroll ) {
		auto const state = barState();
		if( bar_.hitTest(point,state) ) {
			return bar_.onMouseDown(mouse,point,state);
		}
	}
	return std::nullopt;
}

std::optional<Rect> TextArea::onMouseMove(MouseHits mouse, Point point) {
	if( ! parameters_.verticalScroll ) return std::nullopt;
	return bar_.onMouseMove(mouse,point,barState());
}

std::optional<Rect> TextArea::onMouseUp(MouseHits mouse, Point point) {
	if( ! parameters_.verticalScroll ) return std::nullopt;
	return bar_.onMouseUp(mouse,point);
}

}
