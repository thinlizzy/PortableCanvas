#include "TextField.h"

#include "portablecanvas/Canvas.h"
#include "portablecanvas/Font.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/Utf8.h"
#include "portablecanvas/WindowEvents.h"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace pc {

namespace {

constexpr int kPadding = 6;
constexpr int kGlyphRadius = 4;

}

void TextField::paintGlyph(Canvas & canvas) const {
	auto r = rect();
	Point center{.x = r.rightBottom.x - 16,.y = (r.leftTop.y + r.rightBottom.y) / 2 - 2};
	auto color = parameters_.textColor;
	if( *glyph == Glyph::search ) {
		canvas.line(Point{.x = center.x,.y = center.y - kGlyphRadius},Point{.x = center.x + kGlyphRadius,.y = center.y},color);
		canvas.line(Point{.x = center.x + kGlyphRadius,.y = center.y},Point{.x = center.x,.y = center.y + kGlyphRadius},color);
		canvas.line(Point{.x = center.x,.y = center.y + kGlyphRadius},Point{.x = center.x - kGlyphRadius,.y = center.y},color);
		canvas.line(Point{.x = center.x - kGlyphRadius,.y = center.y},Point{.x = center.x,.y = center.y - kGlyphRadius},color);
		canvas.line(
			Point{.x = center.x + kGlyphRadius - 1,.y = center.y + kGlyphRadius - 1},
			Point{.x = center.x + kGlyphRadius + 3,.y = center.y + kGlyphRadius + 3},
			color);
	}
}

TextField::TextField(Rect rect, TextFieldParameters parameters):
	Widget(rect),
	parameters_(std::move(parameters)),
	cursor_(0),
	focused_(false),
	caretVisible_(false)
{
	cursor_ = parameters_.text.size();
}

TextFieldParameters & TextField::parameters() {
	return parameters_;
}

TextFieldParameters const & TextField::parameters() const {
	return parameters_;
}

void TextField::fireChanged() {
	onTextChanged(parameters_.text);
}


std::string const & TextField::text() const {
	return parameters_.text;
}

bool TextField::focusable() const {
	return true;
}

bool TextField::needsTimer() const {
	return true;
}

void TextField::setText(std::string text) {
	parameters_.text = std::move(text);
	cursor_ = parameters_.text.size();
	fireChanged();
}


void TextField::setFocused(bool focused) {
	focused_ = focused;
	if( focused_ ) {
		caretVisible_ = true;
	} else {
		caretVisible_ = false;
	}
}

std::optional<Rect> TextField::onTimer() {
	if( focused_ ) {
		caretVisible_ = ! caretVisible_;
	}
	return changed();
}

void TextField::paintWith(Canvas & canvas, Font const & font) const {
	auto rect = this->rect();
	canvas.fillRect(rect,parameters_.fillColor);
	canvas.rectangle(rect,focused_ ? parameters_.focusedBorderColor : parameters_.borderColor);

	auto metrics = font.metrics();
	int baseline = (rect.leftTop.y + rect.rightBottom.y) / 2 + metrics.ascent - metrics.lineHeight / 2;
	int left = rect.leftTop.x + kPadding;

	Rect inner{
		.leftTop = Point{.x = left,.y = rect.leftTop.y + 2},
		.rightBottom = Point{.x = rect.rightBottom.x - kPadding,.y = rect.rightBottom.y - 2}
	};
	{
		auto clip = canvas.clip(inner);

		if( parameters_.text.empty() ) {
			canvas.textOut(Point{.x = left,.y = baseline},parameters_.hint,font,parameters_.hintColor);
		} else {
			canvas.textOut(Point{.x = left,.y = baseline},parameters_.text,font,parameters_.textColor);
		}

		if( focused_ && caretVisible_ ) {
			int caretX = left + font.measure(std::string_view(parameters_.text).substr(0,cursor_));
			canvas.fillRect(
				Rect{
					.leftTop = Point{.x = caretX,.y = baseline - metrics.ascent},
					.rightBottom = Point{.x = caretX + 1,.y = baseline + metrics.descent}
				},
				parameters_.caretColor);
		}
	}
	if( glyph ) {
		paintGlyph(canvas);
	}
}

std::optional<Rect> TextField::onMouseDown(MouseHits mouse, Point point) {
	if( mouse.leftClick() && contains(point) ) {
		cursor_ = parameters_.text.size();
	}
	return changed();
}

std::optional<Rect> TextField::onKeyDown(Key key, KeyModifiers modifiers) {
	switch( key ) {
		case Key::backspace:
			if( cursor_ > 0 ) {
				std::size_t start = Utf8::previousCodePoint(parameters_.text,cursor_);
				parameters_.text.erase(start,cursor_ - start);
				cursor_ = start;
				fireChanged();
			}
			return changed();
		case Key::deleteKey:
			if( cursor_ < parameters_.text.size() ) {
				std::size_t end = Utf8::nextCodePoint(parameters_.text,cursor_);
				parameters_.text.erase(cursor_,end - cursor_);
				fireChanged();
			}
			return changed();
		case Key::left:
			cursor_ = Utf8::previousCodePoint(parameters_.text,cursor_);
			return changed();
		case Key::right:
			cursor_ = Utf8::nextCodePoint(parameters_.text,cursor_);
			return changed();
		case Key::home:
			cursor_ = 0;
			return changed();
		case Key::end:
			cursor_ = parameters_.text.size();
			return changed();
		case Key::enter:
		case Key::numpadEnter:
			onEnter();
			return std::nullopt;
		default:
			return std::nullopt;
	}
}

std::optional<Rect> TextField::onChar(std::uint32_t codePoint) {
	if( codePoint < 32 || codePoint == 127 ) return std::nullopt;
	std::string encoded = Utf8::encode(codePoint);
	if( encoded.empty() ) return std::nullopt;
	parameters_.text.insert(cursor_,encoded);
	cursor_ += encoded.size();
	fireChanged();
	return changed();
}
}
