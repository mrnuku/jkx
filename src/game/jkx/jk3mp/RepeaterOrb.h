// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// The radius is a square capture size in pixels, independent of model size.
constexpr int RepeaterCaptureJK3MP( bool orb, bool renderToTexture, float distance ) {
	if ( !orb || !renderToTexture || distance <= 0.1f ) {
		return 0;
	}
	return distance < 128 ? 256 : distance < 256 ? 128 : distance < 512 ? 64 : 32;
}

// R_WorldCoordToScreenCoord truncates the projected pixel before the crop.
constexpr int RepeaterCornerJK3MP( int size, int radius, float projected ) {
	const int corner = size - static_cast<int>( projected ) - radius / 2;
	return corner < 0 ? 0 : corner > size - radius ? size - radius : corner;
}

}
