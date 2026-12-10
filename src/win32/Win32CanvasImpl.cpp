#include "Win32CanvasImpl.h"
#include "src/gl/OpenGL.h"
#include <optional>

namespace pc {

Win32CanvasImpl::Win32CanvasImpl(std::optional<Rect> update):
	CanvasImpl(update)
{
}

Win32CanvasImpl::~Win32CanvasImpl() {
	swapBuffers();
}

void Win32CanvasImpl::swapBuffers() {
	SwapBuffers(wglGetCurrentDC());
}

void win32BitmapTextOut(Point p, std::string_view text, Color color) {
	glColor3ub(color.r,color.g,color.b);
	glRasterPos2i(p.x,p.y);
	glPushAttrib(GL_CURRENT_BIT);
	glCallLists(text.size(),GL_UNSIGNED_BYTE,text.data());
	glPopAttrib();
}

void Win32CanvasImpl::bitmapTextOut(Point p, std::string_view text, Color color) {
	win32BitmapTextOut(p,text,color);
}

}
