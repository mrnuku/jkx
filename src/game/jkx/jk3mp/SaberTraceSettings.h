// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
bool SaberPosedJK3MP( );

// CheckSaberDamage uses a point while idle. The SP-style fixed width
// applies only when a second, posed surface test will follow the box.
constexpr float SaberWidthJK3MP( float radius, float extra, bool posed, bool swept, int style, bool alwaysBox ) {
	if ( posed && swept ) {
		return 2.0f;
	}
	if ( !posed && style >= 2 && !alwaysBox ) {
		return radius * 0.4f;
	}
	const float width = radius * 0.5f + extra;
	return width > 0.0f ? width * ( posed ? 3.0f : 1.0f ) : 0.0f;
}

constexpr bool SaberBladeFacesJK3MP( bool swept, bool faces ) {
	return !swept && faces;
}
} // namespace jkx
