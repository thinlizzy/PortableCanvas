#ifndef PORTABLE_CANVAS_COLOR_2024_10_05_H
#define PORTABLE_CANVAS_COLOR_2024_10_05_H

#include <algorithm>
#include <cstdint>

namespace pc {

struct Color {
	std::uint8_t r,g,b;
	// only fillRect honors alpha today; other draws treat colors as opaque
	std::uint8_t a = 255;

	constexpr Color withAlpha(std::uint8_t alpha) const {
		return Color{ .r = r,.g = g,.b = b,.a = alpha };
	}
};

constexpr Color operator+(Color const & c1, Color const & c2) {
	return Color{
		.r = std::uint8_t(c1.r + c2.r),
		.g = std::uint8_t(c1.g + c2.g),
		.b = std::uint8_t(c1.b + c2.b),
		.a = std::uint8_t(std::min(255,int(c1.a) + int(c2.a)))
	};
}

namespace literals {

constexpr Color operator""_r(unsigned long long v) {
	return Color{ .r = std::uint8_t(v) };
}

constexpr Color operator""_g(unsigned long long v) {
	return Color{ .g = std::uint8_t(v) };
}

constexpr Color operator""_b(unsigned long long v) {
	return Color{ .b = std::uint8_t(v) };
}

}

}

#endif
