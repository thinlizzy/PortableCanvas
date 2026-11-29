#include "LinuxCanvasImpl.h"
#include "FontImpl.h"
#include "src/gl/OpenGL.h"

#include <GL/glx.h>

#include <optional>

namespace pc {

LinuxCanvasImpl::LinuxCanvasImpl(std::optional<Rect> update):
	CanvasImpl(update)
{
}

LinuxCanvasImpl::~LinuxCanvasImpl() {
	swapBuffers();
}

void LinuxCanvasImpl::swapBuffers() {
	glXSwapBuffers(glXGetCurrentDisplay(),glXGetCurrentDrawable());
}

void LinuxCanvasImpl::bitmapTextOut(Point p, std::string_view text, Color color) {
	defaultFontTextOut(p,text,color);
}

}
