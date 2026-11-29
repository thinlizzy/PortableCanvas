#ifndef PORTABLE_CANVAS_FONT_IMPL_2607301715_H
#define PORTABLE_CANVAS_FONT_IMPL_2607301715_H

#include "GlContext.h"
#include "src/base/Color.h"
#include "src/base/FontImplBase.h"
#include "src/base/FontMetrics.h"
#include "src/base/FontParameters.h"
#include "src/base/Point.h"

#include <cstdint>
#include <memory>
#include <string_view>
#include <unordered_map>

namespace pc {

struct Face;

// a fontconfig-resolved TrueType face rasterized with stb_truetype: glyph
// bitmaps become GL_ALPHA textures called through one display list per
// glyph, cached lazily while this font's context is current; families
// fontconfig cannot serve fall back to the bundled DejaVu Sans
class FontImpl: public FontImplBase {
public:
	struct Glyph {
		unsigned int texture = 0;
		unsigned int list = 0;
	};

private:
	std::shared_ptr<GlContext> context_;
	std::shared_ptr<Face> face_;
	float scale_ = 0.f;
	FontMetrics metrics_;
	mutable std::unordered_map<std::uint32_t, Glyph> glyphs_;

public:
	FontImpl(std::shared_ptr<GlContext> context, FontParameters const & parameters);
	~FontImpl();

	FontMetrics metrics() const override { return metrics_; }
	int measure(std::string_view utf8) const override;
	int advance(std::uint32_t codePoint) const override;
	void textOut(Point point, std::string_view utf8, Color color) const override;
};

// draws bytes as glyph indices of the bundled font, for Canvas::textOut
// calls without a Font argument; its display lists belong to whichever
// context is current when it first draws, so they are rebuilt per context
void defaultFontTextOut(Point point, std::string_view text, Color color);

}

#endif
