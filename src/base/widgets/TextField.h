#ifndef PORTABLE_CANVAS_TEXT_FIELD_2026_11_24_H
#define PORTABLE_CANVAS_TEXT_FIELD_2026_11_24_H

#include "Widget.h"
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Color.h"
#include "portablecanvas/Font.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>

namespace pc {

struct TextFieldParameters {
	std::string text;
	std::string hint;
	Color textColor;
	Color hintColor;
	Color borderColor;
	Color focusedBorderColor;
	Color fillColor;
	Color caretColor;
};

// a decorative symbol a field can draw beside its text
enum class Glyph {
	search,
};

// a single-line edit box; the caret blinks while the window timer runs
class TextField: public Widget {
	TextFieldParameters parameters_;
	std::size_t cursor_;
	bool focused_;
	bool caretVisible_;

protected:
	TextFieldParameters & parameters();
	TextFieldParameters const & parameters() const;
	void fireChanged();

private:
	void paintGlyph(Canvas & canvas) const;

public:
	TextField(Rect rect, TextFieldParameters parameters);

	// called when Enter is pressed in the field; defaults to a no-op stub
	std::function<void()> onEnter = [] {};
	// called whenever the typed text changes; defaults to a no-op stub
	std::function<void(std::string_view)> onTextChanged = [](std::string_view) {};
	// draws a fixed symbol near the field's right edge, e.g. a magnifier on
	// a filter field; nullopt (the default) draws nothing
	std::optional<Glyph> glyph;
	std::string const & text() const;
	void setText(std::string text);

	bool focusable() const override;
	bool needsTimer() const override;
	void setFocused(bool focused) override;
	std::optional<Rect> onTimer() override;

	void paintWith(Canvas & canvas, Font const & font) const override;
	std::optional<Rect> onMouseDown(MouseHits mouse, Point point) override;
	std::optional<Rect> onKeyDown(Key key, KeyModifiers modifiers) override;
	std::optional<Rect> onChar(std::uint32_t codePoint) override;
};

}

#endif
