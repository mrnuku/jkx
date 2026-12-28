// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int overlayFadeTime = 200;

constexpr float OverlayAlpha( int remaining ) {
	return remaining <= 0 ? 0.f : remaining < overlayFadeTime ? float( remaining ) / overlayFadeTime : 1.f;
}

// CG_FadeColor keeps the display opaque until the final 200 ms.
// Native HUD state stores an expiry time. Zero means no notice.
constexpr float FadeColor( int until, int now ) {
	return until && now < until ? OverlayAlpha( until - now ) : 0.f;
}

constexpr float FadeColorMP( int start, int duration, int now ) {
	// OpenJK also drops stale timestamps from before a clock rewind.
	return start > 0 && now >= start && duration > 0 ? OverlayAlpha( duration - ( now - start ) ) : 0.f;
}

constexpr int ViewExtentMP( int extent, int percent ) {
	return ( extent * percent / 100 ) & ~1;
}
}
