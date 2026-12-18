#ifndef PORTABLE_CANVAS_CANVAS_2024_01_25_H
#define PORTABLE_CANVAS_CANVAS_2024_01_25_H

#include <string_view>
#include "Color.h"
#include "Font.h"
#include "Image.h"
#include "ObserverPtr.h"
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
		explicit Clip(Canvas & canvas);
		observer_ptr<Canvas> canvas;
	};

	// scoped guard whose only job is calling popTransform() when it dies: it
	// carries no transformation of its own, whatever the creating call pushed
	// onto the canvas is unwound here. A rotation around a pivot (rotate())
	// is just one example; any transformation the canvas or its OpenGL
	// context incurs is guarded the same way. Draw operations issued while
	// it lives receive the transformation, but a text glyph keeps its shape
	// (the backend rasterizes glyphs as axis-aligned bitmaps), only its
	// position turns, and clips stay in the untransformed coordinates
	class Transform {
	public:
		Transform(Transform && other) noexcept;
		~Transform();
		Transform(Transform const &) = delete;
		Transform & operator=(Transform && other) noexcept;
		Transform & operator=(Transform const &) = delete;

	private:
		friend class Canvas;
		explicit Transform(Canvas & canvas);
		observer_ptr<Canvas> canvas;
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

	Clip clip(Rect rect);

	// rotates the draws issued until the returned Transform dies by the
	// given degrees around the pivot, clockwise on screen
	Transform rotate(Point pivot, double degrees);

protected:
	virtual void pushClip(Rect rect) = 0;
	virtual void popClip() = 0;
	// TODO: implement more pushTransform() overloads for different kinds
	// of transforms, like zooming, etc.
	virtual void pushTransform(Point pivot, double degrees) = 0;
	virtual void popTransform() = 0;
};

}

#endif
