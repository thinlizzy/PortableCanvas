#ifndef PORTABLE_CANVAS_CANVAS_2024_01_25_H
#define PORTABLE_CANVAS_CANVAS_2024_01_25_H

#include <string_view>
#include "Color.h"
#include "Font.h"
#include "Image.h"
#include "Point.h"
#include "Rect.h"

namespace pc {

class Canvas {
public:
	// scoped clipping; the guard restores the previous clip when destroyed
	class Clip {
	public:
		Clip(Clip && other) noexcept;
		~Clip();
		Clip(Clip const &) = delete;
		Clip & operator=(Clip const &) = delete;
		Clip & operator=(Clip && other) noexcept;

	private:
		friend class Canvas;
		explicit Clip(Canvas & canvas): canvas(&canvas) {}
		Canvas * canvas;
	};

	virtual ~Canvas() = 0;

	virtual Canvas & textOut(Point p, std::string_view text, Color color) = 0;

	virtual Canvas & textOut(Point p, std::string_view text, Font const & font, Color color) = 0;

	virtual Canvas & line(Point p1, Point p2, Color color) = 0;

	// the 1px border inside the rect: it paints the rect's edge pixels, so a
	// fillRect of the same rect and this outline cover exactly the same area
	virtual Canvas & rectangle(Rect rect, Color color) = 0;

	virtual Canvas & fillRect(Rect rect, Color color) = 0;

	// fills the rect with its corners cut by quarter circles of the given
	// radius; a radius of half the shorter side rounds it into a stadium, and
	// one of that side's half into an ellipse
	virtual Canvas & roundRect(Rect rect, Color color, int radius) = 0;

	virtual Canvas & drawImage(Point p, Image const & image) = 0;

	virtual Canvas & drawImage(Rect rect, Image const & image) = 0;

	virtual Canvas & drawImage(Point p, int scale, Image const & image) = 0;

	virtual Canvas & drawImage(Point p, float scale, Image const & image) = 0;

	Clip clip(Rect rect) {
		pushClip(rect);
		return Clip(*this);
	}

protected:
	virtual void pushClip(Rect rect) = 0;
	virtual void popClip() = 0;
};

}

#endif
