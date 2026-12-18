#ifndef PORTABLE_CANVAS_SURFACE_2026_12_09_H
#define PORTABLE_CANVAS_SURFACE_2026_12_09_H

#include <memory>
#include <string_view>
#include "Canvas.h"
#include "Image.h"

namespace pc {

class SurfaceImpl;

// an offscreen drawing target that is a texture itself: the Canvas drawing
// operations paint into it, and any canvas of the creating window can draw
// its image. A surface's texture lives in the window's GL context like an
// image's does, so a surface must be destroyed before its window
class Surface: public Canvas {
	std::unique_ptr<SurfaceImpl> impl;
public:
	explicit Surface(std::unique_ptr<SurfaceImpl> impl);
	Surface(Surface &&) noexcept;
	~Surface() override;

	Surface(Surface const &) = delete;
	Surface & operator=(Surface const &) = delete;

	// the surface's own texture, valid as long as the surface is. It must not
	// be sampled by a drawImage while the surface is the drawing target
	Image const & image() const;

	Canvas & textOut(Point p, std::string_view text, Color color) override;
	Canvas & textOut(Point p, std::string_view text, Font const & font, Color color) override;
	Canvas & line(Point p1, Point p2, Color color) override;
	Canvas & rectangle(Rect rect, Color color) override;
	Canvas & fillRect(Rect rect, Color color) override;
	Canvas & roundRect(Rect rect, Color color, int radius) override;
	Canvas & drawImage(Point p, Image const & image) override;
	Canvas & drawImage(Rect rect, Image const & image) override;
	Canvas & drawImage(Point p, int scale, Image const & image) override;
	Canvas & drawImage(Point p, float scale, Image const & image) override;

protected:
	void pushClip(Rect rect) override;
	void popClip() override;
	void pushTransform(Point pivot, double degrees) override;
	void popTransform() override;
};

}

#endif
