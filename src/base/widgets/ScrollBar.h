#ifndef PORTABLE_CANVAS_SCROLL_BAR_2026_11_29_H
#define PORTABLE_CANVAS_SCROLL_BAR_2026_11_29_H

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include "portablecanvas/Color.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"

namespace pc {

struct ScrollBarParameters {
	Color thumbColor;
	Color trackColor;
	int width = 8;
	// a track click moves the view by this many viewport lengths
	float pageStep = 0.9f;
	// the bar runs along x instead of y: the track's x extent is the scroll
	// length and the drag moves along x
	bool horizontal = false;
};

// the scrolling widget's view handed to every scrollbar call: the track
// geometry plus the content metrics, all in the widget's own scroll units
struct ScrollBarState {
	Rect track;
	std::ptrdiff_t content;
	std::ptrdiff_t view;
	std::ptrdiff_t offset;
};

class Canvas;
class ScrollBarImpl;

// a scrollbar owning no viewport: the scrolling widget builds a
// ScrollBarState whenever it paints or handles an event, and every scroll
// request arrives as a delta in that state's units. The orientation chosen
// by ScrollBarParameters::horizontal picks the implementation that runs all
// the calls, so no method checks the orientation at runtime
class ScrollBar {
public:
	explicit ScrollBar(ScrollBarParameters parameters);
	~ScrollBar();
	ScrollBar(ScrollBar const &) = delete;
	ScrollBar & operator=(ScrollBar const &) = delete;

	// called with the requested scroll delta; defaults to a no-op stub, so
	// callers may invoke it without checking; the implementation invokes it
	// by reference, so it is declared before the implementation is built
	std::function<void(std::ptrdiff_t)> onScroll = [](std::ptrdiff_t) {};

	bool hitTest(Point point, ScrollBarState const & state) const;

	// the bar draws itself over the track given in the state
	void paint(Canvas & canvas, ScrollBarState const & state) const;

	std::optional<Rect> onMouseDown(MouseHits mouse, Point point, ScrollBarState const & state);
	std::optional<Rect> onMouseMove(MouseHits mouse, Point point, ScrollBarState const & state);
	std::optional<Rect> onMouseUp(MouseHits mouse, Point point);

private:
	std::unique_ptr<ScrollBarImpl> impl_;
};

}

#endif
