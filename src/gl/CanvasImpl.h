#ifndef PORTABLE_CANVAS_GL_CANVAS_IMPL_2026_11_28_H
#define PORTABLE_CANVAS_GL_CANVAS_IMPL_2026_11_28_H

#include "src/base/Canvas.h"
#include "src/base/Rect.h"
#include <optional>
#include <vector>

namespace pc {

// the OpenGL drawing shared by every backend: it draws in window coordinates
// (top-left origin, set up by the backend before construction) and only the
// given update region of the back buffer is cleared. Backends add the
// present step and the font-less text path
class CanvasImpl: public Canvas {
	std::vector<Rect> clips_;

	void applyClip();

protected:
	// the backend shows the back buffer, its context current; a destructor
	// does not dispatch, so backends call this from their own destructor
	virtual void swapBuffers() = 0;
	// the text path with no Font argument, drawn with whatever glyph lists
	// the backend has bound to the raw byte codes
	virtual void bitmapTextOut(Point p, std::string_view text, Color color) = 0;

public:
	explicit CanvasImpl(std::optional<Rect> update = std::nullopt);
	~CanvasImpl() override;
	CanvasImpl & textOut(Point p, std::string_view text, Color color) override;
	CanvasImpl & textOut(Point p, std::string_view text, Font const & font, Color color) override;
	CanvasImpl & line(Point p1, Point p2, Color color) override;
	CanvasImpl & rectangle(Rect rect, Color color) override;
	CanvasImpl & fillRect(Rect rect, Color color) override;
	CanvasImpl & drawImage(Point p, Image const & image) override;
	CanvasImpl & drawImage(Rect rect, Image const & image) override;
	CanvasImpl & drawImage(Point p, int scale, Image const & image) override;
	CanvasImpl & drawImage(Point p, float scale, Image const & image) override;

	void pushClip(Rect rect) override;
	void popClip() override;
};

} // namespace pc

#endif
