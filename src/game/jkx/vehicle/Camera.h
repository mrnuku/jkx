// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr float SeatHeight( float pitch, bool legacy ) {
	const float top	   = legacy ? 300.0f : 130.0f;
	const float bottom = legacy ? 0.0f : -170.0f;
	// Both walkers have a distinct level-view position. Do not interpolate through zero.
	if ( pitch == 0 ) {
		return legacy ? 200.0f : 30.0f;
	}
	const float height = top - pitch * 10;
	return pitch < 0 ? top : height < bottom ? bottom : height;
}
} // namespace jkx
