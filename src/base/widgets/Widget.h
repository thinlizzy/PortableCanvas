#ifndef PORTABLE_CANVAS_WIDGET_2026_11_24_H
#define PORTABLE_CANVAS_WIDGET_2026_11_24_H

#include "portablecanvas/Canvas.h"
#include "portablecanvas/Font.h"
#include "portablecanvas/ObserverPtr.h"
#include "portablecanvas/Point.h"
#include "portablecanvas/Rect.h"
#include "portablecanvas/WindowEvents.h"
#include <cstdint>
#include <optional>

namespace pc {

// widgets draw with the font the window paints them with, unless setFont gave
// one of their own, so they do not own rendering resources or look up a theme;
// a font set on a widget must outlive it. The event hooks return the client
// area they changed: a valid Rect repaints only that region, an invalid one
// (see Rect::valid) repaints the whole window, and nullopt repaints nothing
class Widget {
	Rect rect_;

// helpers for the region an event hook reports
protected:
	Widget() = default;
	explicit Widget(Rect rect): rect_(rect) {}

	std::optional<Rect> changed() const { return rect_; }
	static std::optional<Rect> changedEverything() { return Rect{}; }

public:
	virtual ~Widget() = default;

	Rect rect() const { return rect_; }
	void setRect(Rect rect) { rect_ = rect; }

	void setFont(Font const & font) { font_ = &font; }
	Font const & fontOrDefault(Font const & fallback) const {
		return font_ ? *font_ : fallback;
	}

	bool contains(Point point) const { return rect_.contains(point); }

	void paint(Canvas & canvas, Font const & font) const {
		paintWith(canvas,fontOrDefault(font));
	}

	virtual bool focusable() const { return false; }
	virtual bool needsTimer() const { return false; }

	virtual void setFocused(bool focused) {}
	virtual std::optional<Rect> onTimer() { return std::nullopt; }
	virtual std::optional<Rect> onMouseDown(MouseHits mouse, Point point) { return std::nullopt; }
	virtual std::optional<Rect> onMouseMove(MouseHits mouse, Point point) { return std::nullopt; }
	virtual std::optional<Rect> onMouseUp(MouseHits mouse, Point point) { return std::nullopt; }
	virtual std::optional<Rect> onKeyDown(Key key, KeyModifiers modifiers) { return std::nullopt; }
	virtual std::optional<Rect> onChar(std::uint32_t codePoint) { return std::nullopt; }
	// positive lines scroll the content up (the wheel tilted away from the user)
	virtual std::optional<Rect> onMouseWheel(int lines, Point point) { return std::nullopt; }

protected:
	virtual void paintWith(Canvas & canvas, Font const & font) const = 0;
	// the font this widget paints with, if it differs from the window's
	observer_ptr<Font const> font_;
};

} // namespace pc

#endif
