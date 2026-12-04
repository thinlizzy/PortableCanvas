#ifndef PORTABLE_CANVAS_SCROLL_BAR_2026_11_29_H
#define PORTABLE_CANVAS_SCROLL_BAR_2026_11_29_H

#include <cstddef>
#include <functional>
#include <optional>
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Color.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"

namespace pc {

struct ScrollBarParameters {
	Color thumbColor;
	Color trackColor;
	int width = 8;
	// a track click moves the view by this many viewport heights
	float pageStep = 0.9f;
};

// the scrolling widget's view handed to every scrollbar call: the track
// geometry plus the content metrics, all in the widget's own scroll units
struct ScrollBarState {
	Rect track;
	std::ptrdiff_t content;
	std::ptrdiff_t view;
	std::ptrdiff_t offset;
};

// a vertical scrollbar owning no viewport: the scrolling widget builds a
// ScrollBarState whenever it paints or handles an event, and every scroll
// request arrives as a delta in that state's units; the bar keeps only the
// thumb drag across calls
class ScrollBar {
	ScrollBarParameters parameters_;
	bool dragging_ = false;
	// the y the last drag move started from
	int dragY_ = 0;

	std::ptrdiff_t maxOffset(ScrollBarState const & state) const;
	bool visible(ScrollBarState const & state) const;
	Rect thumb(ScrollBarState const & state) const;

public:
	explicit ScrollBar(ScrollBarParameters parameters);

	// called with the requested scroll delta; defaults to a no-op stub, so
	// callers may invoke it without checking
	std::function<void(std::ptrdiff_t)> onScroll = [](std::ptrdiff_t) {};

	bool hitTest(Point point, ScrollBarState const & state) const;

	// the bar draws itself over the track given in the state
	void paint(Canvas & canvas, ScrollBarState const & state) const;

	std::optional<Rect> onMouseDown(MouseHits mouse, Point point, ScrollBarState const & state);
	std::optional<Rect> onMouseMove(MouseHits mouse, Point point, ScrollBarState const & state);
	std::optional<Rect> onMouseUp(MouseHits mouse, Point point);
};

}

#endif
