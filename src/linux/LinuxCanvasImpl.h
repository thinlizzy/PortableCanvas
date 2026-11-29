#ifndef PORTABLE_CANVAS_LINUX_CANVAS_IMPL_2607301743_H
#define PORTABLE_CANVAS_LINUX_CANVAS_IMPL_2607301743_H

#include "src/gl/CanvasImpl.h"

namespace pc {

class LinuxCanvasImpl: public CanvasImpl {
protected:
	void swapBuffers() override;
	void bitmapTextOut(Point p, std::string_view text, Color color) override;

public:
	explicit LinuxCanvasImpl(std::optional<Rect> update = std::nullopt);
	~LinuxCanvasImpl() override;
};

}

#endif
