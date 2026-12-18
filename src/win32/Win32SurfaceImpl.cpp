#include "Win32SurfaceImpl.h"
#include "Win32CanvasImpl.h"
#include "src/gl/GlExt.h"
#include "src/gl/OpenGL.h"
#include <stdexcept>

namespace pc {

namespace {

GlExt const & win32Extensions() {
	return GlExt::instance();
}

}

Dimensions Win32SurfaceImpl::TextureView::dimensions() const {
	return owner.dimensions_;
}

unsigned int Win32SurfaceImpl::TextureView::textureId() const {
	return owner.texture;
}

void Win32SurfaceImpl::SurfaceCanvas::swapBuffers() {
	// an offscreen target has nothing to present
}

void Win32SurfaceImpl::SurfaceCanvas::bitmapTextOut(Point p, std::string_view text, Color color) {
	win32BitmapTextOut(p,text,color);
}

Win32SurfaceImpl::Win32SurfaceImpl(std::shared_ptr<GlContext> context, Dimensions dimensions):
	gl(std::move(context)),
	dimensions_(dimensions),
	face(std::make_unique<TextureView>(*this))
{
	if( dimensions.width <= 0 || dimensions.height <= 0 ) throw std::runtime_error("surface dimensions must be positive");
	// the framebuffer stays attached to this thread's current context for
	// the whole creation, and whatever was bound before is bound back. The
	// entry points are resolved with the context current, as wgl expects
	gl->withCurrent([&] {
		auto const & ext = win32Extensions();
		if( ! ext.hasFramebuffers() ) throw std::runtime_error("the OpenGL driver has no framebuffer support");
		GLint bound = 0;
		glGetIntegerv(GlExt::kFramebufferBinding,&bound);
		previousFbo = static_cast<unsigned>(bound);
		glGenTextures(1,&texture);
		glBindTexture(GL_TEXTURE_2D,texture);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
		glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,dimensions_.width,dimensions_.height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
		ext.genFramebuffers(1,&fbo);
		ext.bindFramebuffer(GlExt::kFramebuffer,fbo);
		ext.framebufferTexture2D(GlExt::kFramebuffer,GlExt::kColorAttachment0,GL_TEXTURE_2D,texture,0);
		auto status = ext.checkFramebufferStatus(GlExt::kFramebuffer);
		glBindTexture(GL_TEXTURE_2D,0);
		if( status != GlExt::kFramebufferComplete ) {
			if( fbo != 0 ) { ext.deleteFramebuffers(1,&fbo); fbo = 0; }
			if( texture != 0 ) { glDeleteTextures(1,&texture); texture = 0; }
			throw std::runtime_error("the surface framebuffer is incomplete");
		}
		// the surface starts fully transparent; a clear covers the whole
		// texture whatever the viewport is, but its color is global state
		// the window canvases also clear with
		GLfloat previousClearColor[4];
		glGetFloatv(GL_COLOR_CLEAR_VALUE,previousClearColor);
		glClearColor(0.0f,0.0f,0.0f,0.0f);
		glClear(GL_COLOR_BUFFER_BIT);
		ext.bindFramebuffer(GlExt::kFramebuffer,previousFbo);
		glClearColor(previousClearColor[0],previousClearColor[1],previousClearColor[2],previousClearColor[3]);
	});
}

Win32SurfaceImpl::~Win32SurfaceImpl() noexcept {
	if( texture == 0 ) {
		return;
	}
	if( ! gl || ! gl->valid() ) {
		return;
	}
	try {
		gl->withCurrent([&] {
			auto const & ext = win32Extensions();
			if( fbo != 0 ) { ext.deleteFramebuffers(1,&fbo); fbo = 0; }
			glDeleteTextures(1,&texture);
			texture = 0;
		});
	} catch(...) {
	}
}

void Win32SurfaceImpl::bind() {
	auto const & ext = win32Extensions();
	GLint bound = 0;
	glGetIntegerv(GlExt::kFramebufferBinding,&bound);
	previousFbo = static_cast<unsigned>(bound);
	// the viewport, the scissor box and the enable bits are the state the
	// drawing ops change; the framebuffer itself is not part of the attrib
	// stack, so unbind() restores it explicitly
	glPushAttrib(GL_VIEWPORT_BIT | GL_ENABLE_BIT);
	ext.bindFramebuffer(GlExt::kFramebuffer,fbo);
	glViewport(0,0,dimensions_.width,dimensions_.height);
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	// the same top-left origin window coordinates the back buffer draws in
	glOrtho(0.0f,dimensions_.width,dimensions_.height,0.0f,0.0f,1.0f);
	glMatrixMode(GL_MODELVIEW);
	// the scissor box derives from the viewport, and a stale window clip
	// must not crop the surface
	drawing.syncClip();
}

void Win32SurfaceImpl::unbind() {
	auto const & ext = win32Extensions();
	// a surface clip's scissor must not be re-applied under the restored
	// window viewport when the attrib stack unwinds
	glDisable(GL_SCISSOR_TEST);
	ext.bindFramebuffer(GlExt::kFramebuffer,previousFbo);
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopAttrib();
}

Canvas & Win32SurfaceImpl::textOut(Point p, std::string_view text, Color color) {
	paint([&] { drawing.textOut(p,text,color); });
	return *this;
}

Canvas & Win32SurfaceImpl::textOut(Point p, std::string_view text, Font const & font, Color color) {
	paint([&] { drawing.textOut(p,text,font,color); });
	return *this;
}

Canvas & Win32SurfaceImpl::line(Point p1, Point p2, Color color) {
	paint([&] { drawing.line(p1,p2,color); });
	return *this;
}

Canvas & Win32SurfaceImpl::rectangle(Rect rect, Color color) {
	paint([&] { drawing.rectangle(rect,color); });
	return *this;
}

Canvas & Win32SurfaceImpl::fillRect(Rect rect, Color color) {
	paint([&] { drawing.fillRect(rect,color); });
	return *this;
}

Canvas & Win32SurfaceImpl::roundRect(Rect rect, Color color, int radius) {
	paint([&] { drawing.roundRect(rect,color,radius); });
	return *this;
}

Canvas & Win32SurfaceImpl::drawImage(Point p, Image const & image) {
	paint([&] { drawing.drawImage(p,image); });
	return *this;
}

Canvas & Win32SurfaceImpl::drawImage(Rect rect, Image const & image) {
	paint([&] { drawing.drawImage(rect,image); });
	return *this;
}

Canvas & Win32SurfaceImpl::drawImage(Point p, int scale, Image const & image) {
	paint([&] { drawing.drawImage(p,scale,image); });
	return *this;
}

Canvas & Win32SurfaceImpl::drawImage(Point p, float scale, Image const & image) {
	paint([&] { drawing.drawImage(p,scale,image); });
	return *this;
}

void Win32SurfaceImpl::pushClip(Rect rect) {
	paint([&] { drawing.pushClip(rect); });
}

void Win32SurfaceImpl::popClip() {
	paint([&] { drawing.popClip(); });
}

void Win32SurfaceImpl::pushTransform(Point pivot, double degrees) {
	paint([&] { drawing.pushTransform(pivot,degrees); });
}

void Win32SurfaceImpl::popTransform() {
	paint([&] { drawing.popTransform(); });
}

}
