#ifndef PORTABLE_CANVAS_WINDOW_IMPL_2024_01_31_H
#define PORTABLE_CANVAS_WINDOW_IMPL_2024_01_31_H

#include "src/base/Font.h"
#include "src/base/FontParameters.h"
#include "src/base/Image.h"
#include "src/base/WindowImplBase.h"
#include "src/base/WindowParameters.h"
#include <memory>
#include <optional>
#include <windows.h>

namespace pc {

class GlContext;
class Surface;

class WindowImpl : public WindowImplBase {
	static constexpr UINT_PTR kTimerId = 1;
	UINT_PTR timerId = 0;
	wchar_t pendingHighSurrogate = 0;

	void releaseGl();
	void release();

public:
	HWND hwnd;
	std::shared_ptr<GlContext> gl;
	bool visible;

	WindowImpl(WindowParameters parameters, WNDCLASSW const & windowClass);
	~WindowImpl() override;
	LRESULT processMessage(UINT message, WPARAM wParam, LPARAM lParam);

	void invalidate(Rect region) override;
	void repaint() override;
	void close();
	void startTimer(int milliseconds) override;
	void stopTimer() override;

	bool canCreateSurface() const;
	Image createImage(Dimensions dimensions, BytesPerPixel bpp, ImageBuffer bytes);
	Font createFont(FontParameters const & parameters);
	Surface createSurface(Dimensions dimensions);
};

}

#endif
