#ifndef PORTABLE_CANVAS_WINDOW_2024_01_29_H
#define PORTABLE_CANVAS_WINDOW_2024_01_29_H

#include "Font.h"
#include "FontParameters.h"
#include "Image.h"
#include "Rect.h"
#include "Surface.h"
#include "WindowEvents.h"
#include "widgets/Widget.h"
#include <cstddef>
#include <memory>

namespace pc {

class WindowImpl;

class Window {
	friend class Application;
	friend class ApplicationImpl;
	std::unique_ptr<WindowImpl> impl;
public:
	explicit Window(WindowImpl * impl);
	~Window();

	void onPaint(PaintEvent event);
	void onKeyDown(KeyDownEvent event);
	void onChar(CharEvent event);
	void onMouseDown(MouseDownEvent event);
	void onMouseMove(MouseMoveEvent event);
	void onMouseUp(MouseUpEvent event);
	void onMouseWheel(MouseWheelEvent event);
	void onClose(CloseEvent event);
	void onTimer(TimerEvent event);

	// the implementation routes every event it receives to the widgets added
	// with addWidget and paints them after the paint handler, so handlers
	// never paint or dispatch them by hand. Tab moves focus, and a focused
	// widget that needs a timer keeps the window timer running. The window
	// borrows the widgets: the screen that owns them must call clearWidgets
	// before destroying them
	void addWidget(Widget & widget);
	void clearWidgets();
	void focusWidget(std::size_t index);
	void focusWidget(Widget & widget);
	std::size_t focusedWidget() const;

	// the font the window paints its widgets with
	void setFont(Font const & font);

	void repaint();
	// asks the window to redraw only this region of the client area
	void invalidate(Rect region);
	bool visible() const;
	void close();

	// the timer wakes the window repeatedly; stop it when no widget needs it
	void startTimer(int milliseconds);
	void stopTimer();

	Image createImage(Dimensions dimensions, BytesPerPixel bpp, ImageBuffer bytes);
	Font createFont(FontParameters const & parameters);

	// true when this window's OpenGL driver supports the framebuffer objects
	// createSurface needs, so callers can check the capability once instead
	// of catching createSurface's throw on every call; never throws
	bool canCreateSurface() const;

	// an offscreen RGBA canvas cleared to transparent, whose image() can be
	// drawn by this window's canvases; throws when the driver has no
	// framebuffer support, which canCreateSurface() answers without throwing
	Surface createSurface(Dimensions dimensions);
};

}

#endif
