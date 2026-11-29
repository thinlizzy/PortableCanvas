#ifndef PORTABLE_CANVAS_FONT_IMPL_BASE_2026_11_28_H
#define PORTABLE_CANVAS_FONT_IMPL_BASE_2026_11_28_H

#include <cstdint>
#include <string_view>
#include "Color.h"
#include "FontMetrics.h"
#include "Point.h"

namespace pc {

// the platform-neutral face of a font implementation: the shared GL code
// paints text through it without knowing which backend rasterized the glyphs
class FontImplBase {
public:
	virtual ~FontImplBase() = default;

	virtual FontMetrics metrics() const = 0;
	virtual int measure(std::string_view utf8) const = 0;
	virtual int advance(std::uint32_t codePoint) const = 0;
	virtual void textOut(Point point, std::string_view utf8, Color color) const = 0;
};

} // namespace pc

#endif
