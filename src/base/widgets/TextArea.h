#ifndef PORTABLE_CANVAS_TEXT_AREA_2026_11_27_H
#define PORTABLE_CANVAS_TEXT_AREA_2026_11_27_H

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Color.h"
#include "portablecanvas/Font.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"
#include "Widget.h"

namespace pc {

struct TextAreaParameters {
	Rect rect;
	Color textColor;
	Color fillColor;
	Color borderColor;
	Color scrollbarColor;
	bool wordWrap = true;
	bool verticalScroll = true;
	// chat boxes sit at the bottom of their area; documents start at the top
	bool alignBottom = false;
};

// a read-only multi-line text box for chat-style output: lines may override
// the default color, word wrap and vertical scrolling can be turned off, and
// with scrolling enabled the mouse wheel or a dragged thumb move the view
class TextArea: public Widget {
	static constexpr int kWheelLines = 3;

	struct Line {
		std::string text;
		std::optional<Color> color;
	};

	TextAreaParameters parameters_;
	std::vector<Line> lines_;
	std::size_t maxLines_ = 0;  // 0 keeps every line
	// the first visible wrapped line; SIZE_MAX sticks the view to the newest
	// lines, and every consumer clamps it into range
	std::size_t scroll_ = std::size_t(-1);
	bool draggingThumb_ = false;

	// metrics cached by paintWith; the wheel and the thumb act outside painting
	mutable std::size_t viewLines_ = 0;
	mutable std::size_t contentLines_ = 0;
	mutable Rect thumb_ = {};
	mutable int trackTop_ = 0;
	mutable int trackHeight_ = 0;
	mutable int lastDragY_ = 0;

public:
	explicit TextArea(TextAreaParameters parameters);

	void setWordWrap(bool wrap) { parameters_.wordWrap = wrap; }
	void setVerticalScroll(bool scroll) { parameters_.verticalScroll = scroll; }
	void setMaxLines(std::size_t maxLines) { maxLines_ = maxLines; }

	// a line color overrides the default one when present
	void appendLine(std::string text, std::optional<Color> color = std::nullopt);
	void setLines(std::vector<std::string> lines);
	void clear();
	std::size_t lineCount() const { return lines_.size(); }
	bool atBottom() const { return scroll_ == std::size_t(-1) || scroll_ >= maxScroll(); }

	void setRect(Rect rect) override;
	void paintWith(Canvas & canvas, Font const & font) const override;
	std::optional<Rect> onMouseWheel(int lines, Point point) override;
	std::optional<Rect> onMouseDown(MouseHits mouse, Point point) override;
	std::optional<Rect> onMouseMove(MouseHits mouse, Point point) override;
	std::optional<Rect> onMouseUp(MouseHits mouse, Point point) override;

private:
	std::vector<std::pair<std::string,Color>> wrapped(Font const & font, int width) const;
	std::size_t maxScroll() const { return contentLines_ > viewLines_ ? contentLines_ - viewLines_ : 0; }
	std::size_t firstVisible() const { return std::min(scroll_,maxScroll()); }
};

}

#endif
