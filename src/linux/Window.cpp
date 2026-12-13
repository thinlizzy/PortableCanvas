#include "src/base/Window.h"

#include "WindowImpl.h"
#include "src/base/Rect.h"

#include <utility>

namespace pc {

Window::Window(WindowImpl * impl): impl(impl) {
}

Window::~Window() {}

void Window::onPaint(PaintEvent event) { impl->onPaint(std::move(event)); }
void Window::onKeyDown(KeyDownEvent event) { impl->onKeyDown(std::move(event)); }
void Window::onChar(CharEvent event) { impl->onChar(std::move(event)); }
void Window::onMouseDown(MouseDownEvent event) { impl->onMouseDown(std::move(event)); }
void Window::onMouseMove(MouseMoveEvent event) { impl->onMouseMove(std::move(event)); }
void Window::onMouseUp(MouseUpEvent event) { impl->onMouseUp(std::move(event)); }
void Window::onMouseWheel(MouseWheelEvent event) { impl->onMouseWheel(std::move(event)); }
void Window::onClose(CloseEvent event) { impl->onClose(std::move(event)); }
void Window::onTimer(TimerEvent event) { impl->onTimer(std::move(event)); }

void Window::addWidget(Widget & widget) { impl->addWidget(widget); }
void Window::clearWidgets() { impl->clearWidgets(); }
void Window::focusWidget(std::size_t index) { impl->focusWidget(index); }
void Window::focusWidget(Widget & widget) { impl->focusWidget(widget); }
std::size_t Window::focusedWidget() const { return impl->focusedWidget(); }
void Window::setFont(Font const & font) { impl->setFont(font); }

void Window::repaint() { impl->repaint(); }

void Window::invalidate(Rect region) { impl->invalidate(region); }

bool Window::visible() const { return impl->visible; }

void Window::close() { impl->close(); }

void Window::startTimer(int milliseconds) { impl->startTimer(milliseconds); }

void Window::stopTimer() { impl->stopTimer(); }

Image Window::createImage(Dimensions dimensions, BytesPerPixel bpp, ImageBuffer bytes) {
	return impl->createImage(dimensions,bpp,bytes);
}

Font Window::createFont(FontParameters const & parameters) {
	return impl->createFont(parameters);
}

bool Window::canCreateSurface() const {
	return impl->canCreateSurface();
}

Surface Window::createSurface(Dimensions dimensions) {
	return impl->createSurface(dimensions);
}

} // namespace pc
