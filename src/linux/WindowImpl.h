#ifndef PORTABLE_CANVAS_WINDOW_IMPL_2607301742_H
#define PORTABLE_CANVAS_WINDOW_IMPL_2607301742_H

#include "Application.h"
#include "src/base/Font.h"
#include "src/base/FontParameters.h"
#include "src/base/Image.h"
#include "src/base/WindowImplBase.h"
#include "src/base/WindowParameters.h"

#include <memory>
#include <optional>

namespace pc {

class GlContext;
class Surface;

class WindowImpl: public WindowImplBase {
	Display * display_;
	::Window window_;
	ApplicationImpl * app;
	Colormap colormap = 0;
	XIC inputContext = nullptr;
	int timerFd = -1;
	bool timerArmed = false;
	// X11 window size, kept from ConfigureNotify events
	Dimensions size_;
	// the close was accepted; the application erases the window when the
	// event that set it is done dispatching
	void requestClose();
	void paintNow();
	void handleClientMessage(XClientMessageEvent const & event);

public:
	std::shared_ptr<GlContext> gl;
	bool visible;
	bool closeRequested = false;

	WindowImpl(WindowParameters parameters, ApplicationImpl & app);
	~WindowImpl() override;

	void processEvent(XEvent & event);

	void invalidate(Rect region) override;
	void repaint() override;
	void close();
	void startTimer(int milliseconds) override;
	void stopTimer() override;

	bool canCreateSurface() const;
	Image createImage(Dimensions dimensions, BytesPerPixel bpp, ImageBuffer bytes);
	Font createFont(FontParameters const & parameters);
	Surface createSurface(Dimensions dimensions);

	::Window xWindow() const { return window_; }
	int timerFileDescriptor() const { return timerFd; }
	bool timerActive() const { return timerArmed; }
	void notifyTimer();

	// releases the GL context while the X11 window still exists
	void releaseGl();
};

}

#endif
