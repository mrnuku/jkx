#pragma once

namespace jkx {
// CG_FadeColor keeps the display opaque until the final 200 ms.
// Native HUD state stores an expiry time. Zero means no notice.
constexpr float FadeColor( int until, int now ) {
	if ( !until || now >= until ) {
		return 0;
	}
	return until - now < 200 ? ( until - now ) / 200.0f : 1.0f;
}

constexpr int ViewExtentMP( int extent, int percent ) {
	return ( extent * percent / 100 ) & ~1;
}
}
