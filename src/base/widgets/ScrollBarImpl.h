#ifndef PORTABLE_CANVAS_SCROLL_BAR_IMPL_2026_12_17_H
#define PORTABLE_CANVAS_SCROLL_BAR_IMPL_2026_12_17_H

#include <cstddef>
#include <functional>
#include <optional>
#include <utility>
#include "portablecanvas/Canvas.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"
#include "ScrollBar.h"

namespace pc {

// the shared event flow and drag state of a scrollbar; subclasses give the
// geometry along the scroll axis, so the orientation is fixed per instance
// and no call ever checks which one it is
class ScrollBarImpl {
public:
	explicit ScrollBarImpl(ScrollBarParameters parameters, std::function<void(std::ptrdiff_t)> & onScroll);
	virtual ~ScrollBarImpl() = default;

	bool hitTest(Point point, ScrollBarState const & state) const;

	// the bar draws itself over the track given in the state
	void paint(Canvas & canvas, ScrollBarState const & state) const;

	std::optional<Rect> onMouseDown(MouseHits mouse, Point point, ScrollBarState const & state);
	std::optional<Rect> onMouseMove(MouseHits mouse, Point point, ScrollBarState const & state);
	std::optional<Rect> onMouseUp(MouseHits mouse, Point point);

protected:
	ScrollBarParameters parameters_;
	// the scroll request callback owned by the scrollbar front
	std::function<void(std::ptrdiff_t)> & onScroll_;
	bool dragging_ = false;
	// the coordinate along the scroll axis the last drag move started from
	int dragPos_ = 0;

	// the track extent along the scroll axis
	virtual std::ptrdiff_t trackLength(Rect const & track) const = 0;
	// the point coordinate the drag reads along the scroll axis
	virtual int dragCoord(Point point) const = 0;
	// the thumb rect for the state's current offset
	virtual Rect thumb(ScrollBarState const & state) const = 0;

	std::ptrdiff_t maxOffset(ScrollBarState const & state) const;
	bool visible(ScrollBarState const & state) const;
	// the thumb's offset and length along the scroll axis for the state's
	// current offset
	std::pair<std::ptrdiff_t,std::ptrdiff_t> thumbMetrics(ScrollBarState const & state) const;
};

// runs along y, the thumb hugs the track's right edge
class VerticalScrollBarImpl final: public ScrollBarImpl {
public:
	explicit VerticalScrollBarImpl(ScrollBarParameters parameters, std::function<void(std::ptrdiff_t)> & onScroll);

protected:
	std::ptrdiff_t trackLength(Rect const & track) const override;
	int dragCoord(Point point) const override;
	Rect thumb(ScrollBarState const & state) const override;
};

// runs along x, the thumb spans the track's full height
class HorizontalScrollBarImpl final: public ScrollBarImpl {
public:
	explicit HorizontalScrollBarImpl(ScrollBarParameters parameters, std::function<void(std::ptrdiff_t)> & onScroll);

protected:
	std::ptrdiff_t trackLength(Rect const & track) const override;
	int dragCoord(Point point) const override;
	Rect thumb(ScrollBarState const & state) const override;
};

}

#endif