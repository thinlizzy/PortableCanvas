#include "CanvasImpl.h"
#include "GlExt.h"
#include "OpenGL.h"
#include <algorithm>
#include <cmath>
#include <optional>

namespace pc {

CanvasImpl::CanvasImpl(std::optional<Rect> update): offscreen(false) {
	applyUpdate(update);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

CanvasImpl::CanvasImpl(Offscreen, std::optional<Rect> update): offscreen(true) {
	applyUpdate(update);
}

void CanvasImpl::applyUpdate(std::optional<Rect> update) {
	// with double buffering the back buffer keeps the previous frame outside
	// the update region, so it must be kept intact: the region acts as the
	// frame's implicit clip and neither the clear nor any draw may touch
	// pixels beyond it
	if( update ) {
		clips_.push_back(*update);
		applyClip();
	}
}

CanvasImpl::~CanvasImpl() {
	if( offscreen ) {
		return;
	}
	// the scissor of a clipped frame would otherwise leak into the next
	// canvas built on this context
	glDisable(GL_SCISSOR_TEST);
}

void CanvasImpl::syncClip() {
	applyClip();
}

CanvasImpl & CanvasImpl::textOut(Point p, std::string_view text, Font const & font, Color color) {
	font.impl->textOut(p,text,color);
	return *this;
}

CanvasImpl & CanvasImpl::textOut(Point p, std::string_view text, Color color) {
	bitmapTextOut(p,text,color);
	return *this;
}

CanvasImpl & CanvasImpl::line(Point p1, Point p2, Color color) {
	glBegin(GL_LINES);
	glColor3ub(color.r,color.g,color.b);
	glVertex2i(p1.x,p1.y);
	glVertex2i(p2.x,p2.y);
	glEnd();
	return *this;
}

CanvasImpl & CanvasImpl::rectangle(Rect rect, Color color) {
	// a 1px line centered on an integer grid line straddles two pixel rows
	// and gets its outer half eaten by the widget's clip, so the loop runs
	// through the centers of the edge pixels instead: each edge then covers
	// exactly one row/column of the border, matching fillRect's
	// right-bottom-exclusive convention
	if( rect.rightBottom.x <= rect.leftTop.x || rect.rightBottom.y <= rect.leftTop.y ) {
		return *this;
	}
	float left = rect.leftTop.x + 0.5f;
	float top = rect.leftTop.y + 0.5f;
	float right = rect.rightBottom.x - 0.5f;
	float bottom = rect.rightBottom.y - 0.5f;
	glBegin(GL_LINE_LOOP);
	glColor3ub(color.r,color.g,color.b);
	glVertex2f(left,top);
	glVertex2f(right,top);
	glVertex2f(right,bottom);
	glVertex2f(left,bottom);
	glEnd();
	return *this;
}

CanvasImpl & CanvasImpl::fillRect(Rect rect, Color color) {
	bool const blended = color.a < 255;
	if( blended ) {
		glEnable(GL_BLEND);
		GlExt::instance().blendStandard();
	}
	glBegin(GL_QUADS);
	glColor4ub(color.r,color.g,color.b,color.a);
	glVertex2i(rect.leftTop.x,rect.leftTop.y);
	glVertex2i(rect.rightBottom.x,rect.leftTop.y);
	glVertex2i(rect.rightBottom.x,rect.rightBottom.y);
	glVertex2i(rect.leftTop.x,rect.rightBottom.y);
	glEnd();
	if( blended ) {
		glDisable(GL_BLEND);
	}
	return *this;
}

CanvasImpl & CanvasImpl::roundRect(Rect rect, Color color, int radius) {
	int width = rect.rightBottom.x - rect.leftTop.x;
	int height = rect.rightBottom.y - rect.leftTop.y;
	if( width <= 0 || height <= 0 ) {
		return *this;
	}
	int const rad = std::clamp(radius,0,std::min(width,height) / 2);
	bool const blended = color.a < 255;
	if( blended ) {
		glEnable(GL_BLEND);
		GlExt::instance().blendStandard();
	}
	glColor4ub(color.r,color.g,color.b,color.a);
	// the full-height middle band, the two side stubs between the corners
	// and the four corner fans cover the rect without overlapping areas, so
	// a translucent fill blends once
	glBegin(GL_QUADS);
	glVertex2i(rect.leftTop.x + rad,rect.leftTop.y);
	glVertex2i(rect.rightBottom.x - rad,rect.leftTop.y);
	glVertex2i(rect.rightBottom.x - rad,rect.rightBottom.y);
	glVertex2i(rect.leftTop.x + rad,rect.rightBottom.y);
	glVertex2i(rect.leftTop.x,rect.leftTop.y + rad);
	glVertex2i(rect.leftTop.x + rad,rect.leftTop.y + rad);
	glVertex2i(rect.leftTop.x + rad,rect.rightBottom.y - rad);
	glVertex2i(rect.leftTop.x,rect.rightBottom.y - rad);
	glVertex2i(rect.rightBottom.x - rad,rect.leftTop.y + rad);
	glVertex2i(rect.rightBottom.x,rect.leftTop.y + rad);
	glVertex2i(rect.rightBottom.x,rect.rightBottom.y - rad);
	glVertex2i(rect.rightBottom.x - rad,rect.rightBottom.y - rad);
	glEnd();
	// the corners turn clockwise from the upper left, the y axis pointing
	// down: each fan is the quarter between its two tangent edges
	struct Corner {
		Point center;
		double startQuarter;
	};
	Corner const corners[] = {
		{ Point{ .x = rect.leftTop.x + rad,.y = rect.leftTop.y + rad },2.0 },
		{ Point{ .x = rect.rightBottom.x - rad,.y = rect.leftTop.y + rad },3.0 },
		{ Point{ .x = rect.rightBottom.x - rad,.y = rect.rightBottom.y - rad },0.0 },
		{ Point{ .x = rect.leftTop.x + rad,.y = rect.rightBottom.y - rad },1.0 },
	};
	// each corner fan is a quarter arc of kSteps samples around its center,
	// the arc's apex the fan's first vertex; with rad == 0 the quads above
	// already cover the whole rect and the fans degenerate to single points
	constexpr double kPi = 3.14159265358979323846;
	constexpr int kSteps = 16;
	if( rad != 0 ) {
		for( auto const & corner : corners ) {
			glBegin(GL_TRIANGLE_FAN);
			glVertex2i(corner.center.x,corner.center.y);
			for( int step = 0; step <= kSteps; ++step ) {
				double const angle = (corner.startQuarter + double(step) / kSteps) * kPi / 2;
				glVertex2i(
					corner.center.x + int(std::cos(angle) * rad + 0.5),
					corner.center.y + int(std::sin(angle) * rad + 0.5));
			}
			glEnd();
		}
	}
	if( blended ) {
		glDisable(GL_BLEND);
	}
	return *this;
}

CanvasImpl & CanvasImpl::drawImage(Point p, Image const & image) {
	auto r = Rect::open(p,image.dimensions());
	return drawImage(r,image);
}

CanvasImpl & CanvasImpl::drawImage(Point p, int scale, Image const & image) {
	auto r = Rect::open(p,image.dimensions() * scale);
	return drawImage(r,image);
}

CanvasImpl & CanvasImpl::drawImage(Point p, float scale, Image const & image) {
	auto r = Rect::open(p,image.dimensions() * scale);
	return drawImage(r,image);
}

CanvasImpl & CanvasImpl::drawImage(Rect r, Image const & image) {
	// the blend factors depend on the texture's alpha convention: a
	// premultiplied texture must not be scaled by its alpha a second time
	auto const & ext = GlExt::instance();
	bool const blendWas = glIsEnabled(GL_BLEND) != GL_FALSE;
	bool const premultiplied = image.impl->premultiplied();
	glEnable(GL_BLEND);
	if( premultiplied ) {
		glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
	} else {
		ext.blendStandard();
	}
	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D,image.impl->textureId());
	glColor4f(1.0,1.0,1.0,1.0); // TODO remove glColor4f() when figuring out how to do it
	// a bottom-up texture keeps its visual top edge at t = 1
	auto const flipped = image.impl->bottomUp();
	auto const vTop = flipped ? 1.f : 0.f;
	auto const vBottom = flipped ? 0.f : 1.f;
	glBegin(GL_QUADS);
	glTexCoord2f(0.f,vTop),
	glVertex2i(r.leftTop.x,r.leftTop.y);
	glTexCoord2f(1.f,vTop),
	glVertex2i(r.rightBottom.x,r.leftTop.y);
	glTexCoord2f(1.f,vBottom),
	glVertex2i(r.rightBottom.x,r.rightBottom.y);
	glTexCoord2f(0.f,vBottom),
	glVertex2i(r.leftTop.x,r.rightBottom.y);
	glEnd();
	glDisable(GL_TEXTURE_2D);
	if( premultiplied ) {
		ext.blendStandard();
	}
	if( ! blendWas ) {
		glDisable(GL_BLEND);
	}
	return *this;
}

void CanvasImpl::pushClip(Rect rect) {
	if( ! clips_.empty() ) {
		rect = clips_.back().intersect(rect);
	}
	clips_.push_back(rect);
	applyClip();
}

void CanvasImpl::popClip() {
	if( clips_.empty() ) return;
	clips_.pop_back();
	applyClip();
}

void CanvasImpl::pushTransform(Point pivot, double degrees) {
	glPushMatrix();
	glTranslatef(pivot.x,pivot.y,0.0f);
	glRotatef(float(degrees),0.0f,0.0f,1.0f);
	glTranslatef(-pivot.x,-pivot.y,0.0f);
}

void CanvasImpl::popTransform() {
	glPopMatrix();
}

void CanvasImpl::applyClip() {
	if( clips_.empty() ) {
		glDisable(GL_SCISSOR_TEST);
		return;
	}
	GLint viewport[4];
	glGetIntegerv(GL_VIEWPORT,viewport);
	auto const & rect = clips_.back();
	int width = rect.rightBottom.x - rect.leftTop.x;
	int height = rect.rightBottom.y - rect.leftTop.y;
	glEnable(GL_SCISSOR_TEST);
	glScissor(rect.leftTop.x,viewport[3] - rect.rightBottom.y,std::max(width,0),std::max(height,0));
}

}
