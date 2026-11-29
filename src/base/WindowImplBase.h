#ifndef PORTABLE_CANVAS_WINDOW_IMPL_BASE_2026_11_26_H
#define PORTABLE_CANVAS_WINDOW_IMPL_BASE_2026_11_26_H

#include "Font.h"
#include "ObserverPtr.h"
#include "Rect.h"
#include "WindowEvents.h"
#include "widgets/Widget.h"
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace pc {

// the base every backend WindowImpl derives from: it owns the widget list and
// routes the platform events to the widgets before they reach the user's
// registered handlers. Widgets report the region they changed and only that
// region is invalidated. dispatchPaint draws the widgets whose rects touch the
// update region, clipped to it, right after the paint handler drew the window
// background, so the backends never paint them by hand. Tab moves focus, and a
// focused widget that needs a timer (a caret blink, for example) keeps the
// window timer running
class WindowImplBase {
	static constexpr std::size_t kNoFocus = std::size_t(-1);

protected:
	// wires every event to a no-op, so the dispatchers can call them blindly
	WindowImplBase();
	PaintEvent paintEvent;
	KeyDownEvent keyDownEvent;
	CharEvent charEvent;
	MouseDownEvent mouseDownEvent;
	MouseMoveEvent mouseMoveEvent;
	MouseUpEvent mouseUpEvent;
	MouseWheelEvent wheelEvent;
	CloseEvent closeEvent;
	TimerEvent timerEvent;
	std::vector<observer_ptr<Widget>> widgets; // borrowed; the screens own them
	observer_ptr<Font const> paintFont;

	// the backends call these while processing the matching platform messages
	void dispatchPaint(Canvas & canvas, Rect update);
	void dispatchKeyDown(Key key, KeyModifiers modifiers);
	void dispatchChar(std::uint32_t codePoint);
	void dispatchMouseDown(MouseHits mouse, Point point);
	void dispatchMouseMove(MouseHits mouse, Point point);
	void dispatchMouseUp(MouseHits mouse, Point point);
	void dispatchMouseWheel(int lines, Point point);
	void dispatchTimer();
	// false vetoes the close and keeps the window alive
	bool dispatchClose();

	// merges a widget hook's report into the region the dispatchers invalidate
	static void unionRegion(std::optional<Rect> & dirty, std::optional<Rect> region);
	// invalidates what the widgets' event hooks reported; an invalid region
	// repaints the whole window
	void invalidateWidgets(Rect region);

private:
	std::size_t focusedWidgetIndex = kNoFocus;

	void focusNext(bool reverse);
	void updateTimer();
	void paintWidgets(Canvas & canvas, Rect update) const;

public:
	virtual ~WindowImplBase() = default;

	void onPaint(PaintEvent event) { paintEvent = std::move(event); }
	void onKeyDown(KeyDownEvent event) { keyDownEvent = std::move(event); }
	void onChar(CharEvent event) { charEvent = std::move(event); }
	void onMouseDown(MouseDownEvent event) { mouseDownEvent = std::move(event); }
	void onMouseMove(MouseMoveEvent event) { mouseMoveEvent = std::move(event); }
	void onMouseUp(MouseUpEvent event) { mouseUpEvent = std::move(event); }
	void onMouseWheel(MouseWheelEvent event) { wheelEvent = std::move(event); }
	void onClose(CloseEvent event) { closeEvent = std::move(event); }
	void onTimer(TimerEvent event) { timerEvent = std::move(event); }

	// the window borrows the widgets: the screen that owns them must call
	// clearWidgets before destroying them
	void addWidget(Widget & widget);
	void clearWidgets();
	void focusWidget(std::size_t index);
	void focusWidget(Widget & widget);
	std::size_t focusedWidget() const { return focusedWidgetIndex; }

	// the font dispatchPaint paints the widgets with
	void setFont(Font const & font);

	virtual void invalidate(Rect region) = 0;
	virtual void repaint() = 0;
	virtual void startTimer(int milliseconds) = 0;
	virtual void stopTimer() = 0;
};

} // namespace pc

#endif
