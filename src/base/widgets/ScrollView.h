#ifndef PORTABLE_CANVAS_SCROLL_VIEW_2026_11_29_H
#define PORTABLE_CANVAS_SCROLL_VIEW_2026_11_29_H

#include <cstddef>
#include <functional>
#include <optional>
#include "portablecanvas/widgets/ScrollBar.h"
#include "portablecanvas/Color.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"
#include "portablecanvas/widgets/Widget.h"

namespace pc {

struct ScrollViewParameters {
	Color fillColor;
	Color borderColor;
	Color textColor = Color(255,255,255);
	ScrollBarParameters bar{.thumbColor = Color(128,128,128),.trackColor = Color(40,40,40)};
	int padding = 4;
	// pixels the wheel moves for each line the window reports
	int wheelPixels = 30;
};

// a bordered, clipped box whose content is taller than the box and scrolls
// vertically with a scrollbar; subclasses provide the content height and
// paint callback, the mouse hooks route wheel, thumb drag and track clicks
class ScrollView: public Widget {
	ScrollViewParameters parameters_;
	ScrollBar bar_;
	std::ptrdiff_t offset_;
	std::ptrdiff_t content_;
	bool sticky_;

protected:
	ScrollViewParameters & parameters();
	ScrollViewParameters const & parameters() const;
	bool barHitTest(Point point) const;
	// the scrollbar's view: the track beside the viewport and the current
	// content metrics
	ScrollBarState barState() const;

	// fixed band at the top of the content area that does not scroll
	virtual int pinnedTop() const;
	// the visible scrolling area, in widget coordinates
	Rect viewport() const;
	// pixels of content hidden above the viewport
	std::ptrdiff_t maxOffset() const;
	// content-coordinate y of a widget-coordinate point
	std::ptrdiff_t contentY(Point point) const;
	// called after the offset changed; subclasses may update stickiness
	virtual void didScroll();
	// draws the content; `viewport` is the clipped visible area in widget
	// coordinates, content row y = viewport.top - offset + i * rowHeight
	virtual void paintContent(Canvas & canvas, Font const & font, Rect viewport) const = 0;

public:
	ScrollView(Rect rect, ScrollViewParameters parameters);

	void setContentHeight(std::ptrdiff_t content);
	std::ptrdiff_t contentHeight() const;
	std::ptrdiff_t scrollOffset() const;
	void setScrollOffset(std::ptrdiff_t offset);
	void scrollToBottom();
	bool atBottom() const;
	bool sticksToBottom() const;
	void setSticksToBottom(bool sticky);

	void paintWith(Canvas & canvas, Font const & font) const override;

	std::optional<Rect> onMouseWheel(int lines, Point point) override;
	std::optional<Rect> onMouseDown(MouseHits mouse, Point point) override;
	std::optional<Rect> onMouseMove(MouseHits mouse, Point point) override;
	std::optional<Rect> onMouseUp(MouseHits mouse, Point point) override;
};

}

#endif
