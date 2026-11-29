#include "FontImpl.h"
#include "src/base/CallBeforeExit.h"
#include "src/base/FontParameters.h"
#include "src/base/Utf8.h"
#include "src/gl/OpenGL.h"

#include <GL/glx.h>
#include <fontconfig/fontconfig.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#include <stb/stb_truetype.h>

namespace pc {

// defined in the translation unit generated from third_party/DejaVuSans.ttf
extern unsigned char const dejavuSansTtf[];

}

namespace pc {
namespace {

constexpr float kDefaultFontHeight = 16.f;

// the stb_truetype view into a font file; the bytes must outlive the view,
// so a Face owns both (the bundled face borrows the generated array)
struct Face {
	std::vector<unsigned char> data;
	stbtt_fontinfo info;
};

Face const & bundledFace() {
	static Face face = [] {
		Face loaded;
		auto offset = stbtt_GetFontOffsetForIndex(dejavuSansTtf,0);
		if( offset < 0 || stbtt_InitFont(&loaded.info,dejavuSansTtf,offset) == 0 ) throw std::runtime_error("bundled DejaVu Sans font is invalid");
		return loaded;
	}();
	return face;
}

std::vector<unsigned char> readFile(std::string_view path) {
	std::ifstream input(std::string(path),std::ios::binary);
	return std::vector<unsigned char>(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
}

// fontconfig resolves family/weight/italic to a file; only TrueType outlines
// are accepted because stb_truetype cannot rasterize CFF or .ttc members
std::shared_ptr<Face> matchFace(FontParameters const & parameters) {
	FcPattern * pattern = FcPatternCreate();
	if( pattern == nullptr ) return nullptr;
	auto guard = CallBeforeExit([&] { FcPatternDestroy(pattern); });
	if( ! parameters.family.empty() ) {
		FcPatternAddString(pattern,FC_FAMILY,reinterpret_cast<FcChar8 const *>(parameters.family.c_str()));
	}
	FcPatternAddInteger(pattern,FC_WEIGHT,FcWeightFromOpenType(std::clamp(parameters.weight,100,1000)));
	FcPatternAddInteger(pattern,FC_SLANT,parameters.italic ? FC_SLANT_ITALIC : FC_SLANT_ROMAN);
	FcPatternAddInteger(pattern,FC_FONTFORMAT,FC_FONTFORMAT_TRUETYPE);
	FcResult result = FcResultNoMatch;
	FcPattern * match = FcFontMatch(nullptr,pattern,&result);
	if( match == nullptr ) return nullptr;
	auto matchGuard = CallBeforeExit([&] { FcPatternDestroy(match); });
	FcChar8 * file = nullptr;
	if( FcPatternGetString(match,FC_FILE,0,&file) != FcResultMatch || file == nullptr ) return nullptr;
	int index = 0;
	FcPatternGetInteger(match,FC_INDEX,0,&index);
	auto face = std::make_shared<Face>();
	face->data = readFile(reinterpret_cast<char const *>(file));
	if( face->data.empty() ) return nullptr;
	auto offset = stbtt_GetFontOffsetForIndex(face->data.data(),index);
	if( offset < 0 ) {
		offset = stbtt_GetFontOffsetForIndex(face->data.data(),0);
	}
	if( offset < 0 || stbtt_InitFont(&face->info,face->data.data(),offset) == 0 ) return nullptr;
	return face;
}

std::unordered_map<std::string,std::shared_ptr<Face>> g_faces;
std::mutex g_faceMutex;

// faces are shared across sizes of the same family/weight/italic and fall
// back to the bundled font when fontconfig has no usable match
std::shared_ptr<Face> faceFor(FontParameters const & parameters) {
	std::string key = parameters.family;
	key.push_back('\1');
	key += std::to_string(parameters.weight);
	key.push_back('\1');
	key += parameters.italic ? 'i' : 'r';
	std::lock_guard lock(g_faceMutex);
	auto it = g_faces.find(key);
	if( it != g_faces.end() ) return it->second;
	std::shared_ptr<Face> face;
	try {
		face = matchFace(parameters);
	} catch(...) {
		face = nullptr;
	}
	if( face == nullptr ) {
		face = std::shared_ptr<Face>(std::shared_ptr<Face>(),const_cast<Face *>(&bundledFace()));
	}
	return g_faces.emplace(std::move(key),std::move(face)).first->second;
}

std::uint32_t resolveCodePoint(stbtt_fontinfo const & font, std::uint32_t codePoint) {
	if( stbtt_FindGlyphIndex(&font,int(codePoint)) != 0 ) return codePoint;
	return '?';
}

float advanceOf(stbtt_fontinfo const & font, float scale, std::uint32_t codePoint) {
	int advance = 0;
	int lsb = 0;
	stbtt_GetCodepointHMetrics(&font,int(resolveCodePoint(font,codePoint)),&advance,&lsb);
	return advance*scale;
}

// builds the glyph texture and display list; the GL context must be current
FontImpl::Glyph createGlyph(stbtt_fontinfo const & font, float scale, std::uint32_t codePoint) {
	codePoint = resolveCodePoint(font,codePoint);
	int advance = 0;
	int lsb = 0;
	stbtt_GetCodepointHMetrics(&font,int(codePoint),&advance,&lsb);
	int width = 0;
	int height = 0;
	int xoff = 0;
	int yoff = 0;
	auto bitmap = stbtt_GetCodepointBitmap(&font,0,scale,int(codePoint),&width,&height,&xoff,&yoff);
	auto guard = CallBeforeExit([&] { stbtt_FreeBitmap(bitmap,nullptr); });
	FontImpl::Glyph glyph;
	if( width <= 0 || height <= 0 ) return glyph;
	glPixelStorei(GL_UNPACK_ALIGNMENT,1);
	glGenTextures(1,&glyph.texture);
	glBindTexture(GL_TEXTURE_2D,glyph.texture);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D,0,GL_ALPHA,width,height,0,GL_ALPHA,GL_UNSIGNED_BYTE,bitmap);
	glyph.list = glGenLists(1);
	glNewList(glyph.list,GL_COMPILE);
	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D,glyph.texture);
	glBegin(GL_QUADS);
	glTexCoord2f(0.f,0.f);
	glVertex2f(GLfloat(xoff),GLfloat(yoff));
	glTexCoord2f(1.f,0.f);
	glVertex2f(GLfloat(xoff + width),GLfloat(yoff));
	glTexCoord2f(1.f,1.f);
	glVertex2f(GLfloat(xoff + width),GLfloat(yoff + height));
	glTexCoord2f(0.f,1.f);
	glVertex2f(GLfloat(xoff),GLfloat(yoff + height));
	glEnd();
	glDisable(GL_TEXTURE_2D);
	glTranslatef(GLfloat(advance)*scale,0.f,0.f);
	glEndList();
	glBindTexture(GL_TEXTURE_2D,0);
	return glyph;
}

// the caller must hold a current context and pass decoded code points
void drawGlyphs(stbtt_fontinfo const & font, float scale, std::vector<std::uint32_t> const & codePoints, Point point, Color color, std::unordered_map<std::uint32_t, FontImpl::Glyph> & cache) {
	glPushAttrib(GL_LIST_BIT|GL_TEXTURE_BIT|GL_ENABLE_BIT|GL_PIXEL_MODE_BIT|GL_CURRENT_BIT);
	glColor3ub(color.r,color.g,color.b);
	glPixelStorei(GL_UNPACK_ALIGNMENT,1);
	glRasterPos2i(point.x,point.y);
	for( auto codePoint : codePoints ) {
		auto it = cache.find(codePoint);
		if( it == cache.end() ) {
			it = cache.emplace(codePoint,createGlyph(font,scale,codePoint)).first;
		}
		if( it->second.list != 0 ) {
			glCallList(it->second.list);
		}
	}
	glPopAttrib();
}

}

FontImpl::FontImpl(std::shared_ptr<GlContext> context, FontParameters const & parameters):
	context_(std::move(context)),
	face_(faceFor(parameters)),
	scale_(stbtt_ScaleForPixelHeight(&face_->info,parameters.height))
{
	int ascent = 0;
	int descent = 0;
	int lineGap = 0;
	stbtt_GetFontVMetrics(&face_->info,&ascent,&descent,&lineGap);
	metrics_.ascent = int(std::lround(ascent*scale_));
	metrics_.descent = int(std::lround(-descent*scale_));
	metrics_.lineHeight = int(std::lround((ascent - descent + lineGap)*scale_));
}

FontImpl::~FontImpl() {
	if( context_ == nullptr || ! context_->valid() ) return;

	try {
		context_->withCurrent([this] {
			for( auto && [codePoint,glyph] : glyphs_ ) {
				if( glyph.texture != 0 ) {
					glDeleteTextures(1,&glyph.texture);
				}
				if( glyph.list != 0 ) {
					glDeleteLists(glyph.list,1);
				}
			}
		});
	} catch(...) {
	}
}

int FontImpl::measure(std::string_view utf8) const {
	float width = 0.f;
	for( auto codePoint : Utf8::decode(utf8) ) {
		width += advanceOf(face_->info,scale_,codePoint);
	}
	return int(std::lround(width));
}

int FontImpl::advance(std::uint32_t codePoint) const {
	return int(std::lround(advanceOf(face_->info,scale_,codePoint)));
}

void FontImpl::textOut(Point point, std::string_view utf8, Color color) const {
	if( utf8.empty() ) return;

	drawGlyphs(face_->info,scale_,Utf8::decode(utf8),point,color,glyphs_);
}

// the default font tracks the context that is current while it draws: the
// display lists and textures of a destroyed context are gone with it
namespace {

GLXContext g_defaultFontContext = nullptr;

std::unordered_map<std::uint32_t, FontImpl::Glyph> g_defaultFontGlyphs;

float defaultFontScale() {
	static float scale = stbtt_ScaleForPixelHeight(&bundledFace().info,kDefaultFontHeight);
	return scale;
}

}

void defaultFontTextOut(Point point, std::string_view text, Color color) {
	if( text.empty() ) return;

	auto current = glXGetCurrentContext();
	if( current != g_defaultFontContext ) {
		g_defaultFontGlyphs.clear();
		g_defaultFontContext = current;
	}
	std::vector<std::uint32_t> codePoints;
	codePoints.reserve(text.size());
	for( auto byte : text ) {
		codePoints.push_back(static_cast<unsigned char>(byte));
	}
	drawGlyphs(bundledFace().info,defaultFontScale(),codePoints,point,color,g_defaultFontGlyphs);
}

}
