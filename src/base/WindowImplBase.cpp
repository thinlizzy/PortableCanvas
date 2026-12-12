#include "WindowImplBase.h"

#include <algorithm>
#include <cstddef>

namespace {

constexpr int kCaretBlinkMilliseconds = 500;

// the smallest Rect covering both inputs
pc::Rect boundingBox(pc::Rect a, pc::Rect b) {
	return pc::Rect{
		.leftTop = pc::Point{
			.x = std::min(a.leftTop.x,b.leftTop.x),
			.y = std::min(a.leftTop.y,b.leftTop.y)
		},
		.rightBottom = pc::Point{
			.x = std::max(a.rightBottom.x,b.rightBottom.x),
			.y = std::max(a.rightBottom.y,b.rightBottom.y)
		}
	};
}

} // namespace

namespace pc {

WindowImplBase::WindowImplBase():
	paintEvent([](Canvas &, Rect) {}),
	keyDownEvent([](Key, KeyModifiers) {}),
	charEvent([](std::uint32_t) {}),
	mouseDownEvent([](MouseHits, Point) {}),
	mouseMoveEvent([](MouseHits, Point) {}),
	mouseUpEvent([](MouseHits, Point) {}),
	wheelEvent([](int, Point) {}),
	// a window nobody listened to closes
	closeEvent([] { return true; }),
	timerEvent([] {})
{}

void WindowImplBase::addWidget(Widget & widget) {
	widgets.emplace_back(&widget);
}

void WindowImplBase::clearWidgets() {
	stopTimer();
	widgets.clear();
	focusedWidgetIndex = kNoFocus;
}

void WindowImplBase::focusWidget(std::size_t index) {
	if( index >= widgets.size() || index == focusedWidgetIndex ) return;
	Rect fresh = widgets[index]->rect();
	if( focusedWidgetIndex != kNoFocus ) {
		// both widgets draw their focus border
		fresh = boundingBox(fresh,widgets[focusedWidgetIndex]->rect());
		widgets[focusedWidgetIndex]->setFocused(false);
	}
	focusedWidgetIndex = index;
	widgets[focusedWidgetIndex]->setFocused(true);
	updateTimer();
	invalidateWidgets(fresh);
}

void WindowImplBase::focusWidget(Widget & widget) {
	auto it = std::find_if(widgets.begin(),widgets.end(),
		[&widget](observer_ptr<Widget> const & w) { return w.get() == &widget; });
	if( it != widgets.end() ) {
		focusWidget(std::size_t(it - widgets.begin()));
	}
}

void WindowImplBase::setFont(Font const & font) { paintFont = &font; }

void WindowImplBase::paintWidgets(Canvas & canvas, Rect update) const {
	for( auto && widget : widgets ) {
		auto region = widget->rect().intersect(update);
		if( ! region.valid() ) continue;
		auto clip = canvas.clip(region);
		widget->paint(canvas,*paintFont);
	}
}

void WindowImplBase::updateTimer() {
	if( focusedWidgetIndex != kNoFocus && widgets[focusedWidgetIndex]->needsTimer() ) {
		startTimer(kCaretBlinkMilliseconds);
	} else {
		stopTimer();
	}
}

void WindowImplBase::focusNext(bool reverse) {
	std::size_t count = widgets.size();
	if( count == 0 ) return;

	std::size_t index;
	if( focusedWidgetIndex == kNoFocus ) {
		index = reverse ? count - 1 : 0;
	} else if( reverse ) {
		index = focusedWidgetIndex == 0 ? count - 1 : focusedWidgetIndex - 1;
	} else {
		index = (focusedWidgetIndex + 1) % count;
	}

	for( std::size_t visited = 0; visited < count; ++visited ) {
		if( widgets[index]->focusable() ) {
			focusWidget(index);
			return;
		}
		if( reverse ) {
			index = index == 0 ? count - 1 : index - 1;
		} else {
			index = (index + 1) % count;
		}
	}
}

void WindowImplBase::unionRegion(std::optional<Rect> & dirty, std::optional<Rect> region) {
	if( ! region ) return;
	if( ! region->valid() ) {
		dirty = Rect{};
		return;
	}
	if( ! dirty ) {
		dirty = *region;
	}
	else if( dirty->valid() ) {
		dirty = boundingBox(*dirty,*region);
	}
}

void WindowImplBase::invalidateWidgets(Rect region) {
	if( region.valid() ) {
		invalidate(region);
	} else {
		repaint();
	}
}

void WindowImplBase::dispatchPaint(Canvas & canvas, Rect update) {
	paintEvent(canvas,update);
	if( ! paintFont ) return;
	// clip so a widget that overshoots its rect cannot spill outside the update
	auto clip = canvas.clip(update);
	paintWidgets(canvas,update);
}

void WindowImplBase::dispatchKeyDown(Key key, KeyModifiers modifiers) {
	std::optional<Rect> dirty;
	if( ! widgets.empty() ) {
		if( key == Key::tab ) {
			focusNext(modifiers.shiftPressed);
		} else if( focusedWidgetIndex != kNoFocus ) {
			unionRegion(dirty,widgets[focusedWidgetIndex]->onKeyDown(key,modifiers));
		}
	}
	if( dirty ) {
		invalidateWidgets(*dirty);
	}
	keyDownEvent(key,modifiers);
}

void WindowImplBase::dispatchChar(std::uint32_t codePoint) {
	std::optional<Rect> dirty;
	if( focusedWidgetIndex != kNoFocus ) {
		dirty = widgets[focusedWidgetIndex]->onChar(codePoint);
	}
	if( dirty ) {
		invalidateWidgets(*dirty);
	}
	charEvent(codePoint);
}

void WindowImplBase::dispatchMouseDown(MouseHits mouse, Point point) {
	std::optional<Rect> dirty;
	if( ! widgets.empty() && mouse.leftClick() ) {
		for( std::size_t index = widgets.size(); index-- > 0; ) {
			auto && widget = widgets[index];
			if( ! widget->contains(point) ) continue;
			if( widget->focusable() ) {
				focusWidget(index);
			}
			unionRegion(dirty,widget->onMouseDown(mouse,point));
			break;
		}
	}
	if( dirty ) {
		invalidateWidgets(*dirty);
	}
	mouseDownEvent(mouse,point);
}

void WindowImplBase::dispatchMouseMove(MouseHits mouse, Point point) {
	std::optional<Rect> dirty;
	for( auto && widget : widgets ) {
		unionRegion(dirty,widget->onMouseMove(mouse,point));
	}
	if( dirty ) {
		invalidateWidgets(*dirty);
	}
	mouseMoveEvent(mouse,point);
}

void WindowImplBase::dispatchMouseUp(MouseHits mouse, Point point) {
	std::optional<Rect> dirty;
	for( auto && widget : widgets ) {
		unionRegion(dirty,widget->onMouseUp(mouse,point));
	}
	if( dirty ) {
		invalidateWidgets(*dirty);
	}
	mouseUpEvent(mouse,point);
}

void WindowImplBase::dispatchMouseWheel(int lines, Point point) {
	std::optional<Rect> dirty;
	if( ! widgets.empty() ) {
		for( std::size_t index = widgets.size(); index-- > 0; ) {
			auto && widget = widgets[index];
			if( ! widget->contains(point) ) continue;
			dirty = widget->onMouseWheel(lines,point);
			break;
		}
	}
	if( dirty ) {
		invalidateWidgets(*dirty);
	}
	wheelEvent(lines,point);
}

void WindowImplBase::dispatchTimer() {
	std::optional<Rect> dirty;
	if( focusedWidgetIndex != kNoFocus && widgets[focusedWidgetIndex]->needsTimer() ) {
		dirty = widgets[focusedWidgetIndex]->onTimer();
	}
	if( dirty ) {
		invalidateWidgets(*dirty);
	}
	timerEvent();
}

bool WindowImplBase::dispatchClose() {
	return closeEvent();
}

} // namespace pc
