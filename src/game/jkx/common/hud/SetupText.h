// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

struct setupCaptionMP_t {
	float y;
	float scale;
};

// Item_Paint keeps a centered description on one line and restores its lower
// edge after shrinking. Academy's footer comes after the description, so
// constrain the actual ink too, including descenders outside the point size.
constexpr setupCaptionMP_t SetupCaptionMP( float y, float scale, float advance, float width, float point, float inkTop,
										   float inkBottom, float upper, float lower ) {
	if ( advance <= 0 || width <= 0 || lower <= upper || scale <= 0 ) {
		return { y, 0 };
	}
	const float requested = scale;
	if ( advance * scale > width ) {
		scale = width / advance;
	}
	if ( ( inkBottom - inkTop ) * scale > lower - upper ) {
		scale = ( lower - upper ) / ( inkBottom - inkTop );
	}
	y += point * ( requested - scale );
	if ( y + inkBottom * scale > lower ) {
		y = lower - inkBottom * scale;
	}
	if ( y + inkTop * scale < upper ) {
		y = upper - inkTop * scale;
	}
	return { y, scale };
}

} // namespace jkx
