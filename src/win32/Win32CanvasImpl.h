#ifndef PORTABLE_CANVAS_WIN32_CANVAS_IMPL_2026_11_28_H
#define PORTABLE_CANVAS_WIN32_CANVAS_IMPL_2026_11_28_H

#include "src/gl/CanvasImpl.h"

namespace pc {

// the display-list text path of the Win32 contexts, shared with the
// offscreen surface canvas
void win32BitmapTextOut(Point p, std::string_view text, Color color);

class Win32CanvasImpl: public CanvasImpl {
protected:
	void swapBuffers() override;
	void bitmapTextOut(Point p, std::string_view text, Color color) override;

public:
	explicit Win32CanvasImpl(std::optional<Rect> update = std::nullopt);
	~Win32CanvasImpl() override;
};

} // namespace pc

#endif
