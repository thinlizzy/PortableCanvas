#include "LinuxSurfaceImpl.h"
#include "FontImpl.h"
#include "src/gl/GlExt.h"
#include "src/gl/OpenGL.h"

#include <stdexcept>

namespace pc {

namespace {

GlExt const & linuxExtensions() {
	return GlExt::instance();
}

}

Dimensions LinuxSurfaceImpl::TextureView::dimensions() const {
	return owner.dimensions_;
}

unsigned int LinuxSurfaceImpl::TextureView::textureId() const {
	return owner.texture;
}

void LinuxSurfaceImpl::SurfaceCanvas::swapBuffers() {
	// an offscreen target has nothing to present
}

void LinuxSurfaceImpl::SurfaceCanvas::bitmapTextOut(Point p, std::string_view text, Color color) {
	defaultFontTextOut(p,text,color);
}

LinuxSurfaceImpl::LinuxSurfaceImpl(std::shared_ptr<GlContext> context, Dimensions dimensions):
	gl(std::move(context)),
	dimensions_(dimensions),
	face(std::make_unique<TextureView>(*this))
{
	if( dimensions.width <= 0 || dimensions.height <= 0 ) throw std::runtime_error("surface dimensions must be positive");
	// the framebuffer stays attached to this thread's current context for
	// the whole creation, and whatever was bound before is bound back. The
	// entry points are resolved with the context current, as GLX expects
	gl->withCurrent([&] {
		auto const & ext = linuxExtensions();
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

LinuxSurfaceImpl::~LinuxSurfaceImpl() noexcept {
	if( texture == 0 ) {
		return;
	}
	if( ! gl || ! gl->valid() ) {
		return;
	}
	try {
		gl->withCurrent([&] {
			auto const & ext = linuxExtensions();
			if( fbo != 0 ) { ext.deleteFramebuffers(1,&fbo); fbo = 0; }
			glDeleteTextures(1,&texture);
			texture = 0;
		});
	} catch(...) {
	}
}

void LinuxSurfaceImpl::bind() {
	auto const & ext = linuxExtensions();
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

void LinuxSurfaceImpl::unbind() {
	auto const & ext = linuxExtensions();
	// a surface clip's scissor must not be re-applied under the restored
	// window viewport when the attrib stack unwinds
	glDisable(GL_SCISSOR_TEST);
	ext.bindFramebuffer(GlExt::kFramebuffer,previousFbo);
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopAttrib();
}

Canvas & LinuxSurfaceImpl::textOut(Point p, std::string_view text, Color color) {
	paint([&] { drawing.textOut(p,text,color); });
	return *this;
}

Canvas & LinuxSurfaceImpl::textOut(Point p, std::string_view text, Font const & font, Color color) {
	paint([&] { drawing.textOut(p,text,font,color); });
	return *this;
}

Canvas & LinuxSurfaceImpl::line(Point p1, Point p2, Color color) {
	paint([&] { drawing.line(p1,p2,color); });
	return *this;
}

Canvas & LinuxSurfaceImpl::rectangle(Rect rect, Color color) {
	paint([&] { drawing.rectangle(rect,color); });
	return *this;
}

Canvas & LinuxSurfaceImpl::fillRect(Rect rect, Color color) {
	paint([&] { drawing.fillRect(rect,color); });
	return *this;
}

Canvas & LinuxSurfaceImpl::roundRect(Rect rect, Color color, int radius) {
	paint([&] { drawing.roundRect(rect,color,radius); });
	return *this;
}

Canvas & LinuxSurfaceImpl::drawImage(Point p, Image const & image) {
	paint([&] { drawing.drawImage(p,image); });
	return *this;
}

Canvas & LinuxSurfaceImpl::drawImage(Rect rect, Image const & image) {
	paint([&] { drawing.drawImage(rect,image); });
	return *this;
}

Canvas & LinuxSurfaceImpl::drawImage(Point p, int scale, Image const & image) {
	paint([&] { drawing.drawImage(p,scale,image); });
	return *this;
}

Canvas & LinuxSurfaceImpl::drawImage(Point p, float scale, Image const & image) {
	paint([&] { drawing.drawImage(p,scale,image); });
	return *this;
}

void LinuxSurfaceImpl::pushClip(Rect rect) {
	paint([&] { drawing.pushClip(rect); });
}

void LinuxSurfaceImpl::popClip() {
	paint([&] { drawing.popClip(); });
}

void LinuxSurfaceImpl::pushTransform(Point pivot, double degrees) {
	paint([&] { drawing.pushTransform(pivot,degrees); });
}

void LinuxSurfaceImpl::popTransform() {
	paint([&] { drawing.popTransform(); });
}

}
