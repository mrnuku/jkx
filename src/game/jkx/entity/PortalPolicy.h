// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {
constexpr int PORTAL_LINK_MS = 100;

constexpr float SkyPortalCoordinate( gameVariant_t variant, float anchor, float eye, float origin, float scale ) {
	return variant == gameVariant_t::JK3MP ? anchor + ( eye - origin ) * scale : anchor;
}

// Converted Academy sky stages use global7 to keep the cubemap behind
// the secondary scene. The primary view must not paint over that scene.
constexpr int SKY_PORTAL_PARM = 7;

constexpr bool PortalIsMirror( float dx, float dy, float dz ) {
	return dx == 0.0f && dy == 0.0f && dz == 0.0f;
}

constexpr bool PortalAutoCycle( bool multiplayer, bool named, bool multiple ) {
	return !multiplayer && !named && multiple;
}

constexpr int PortalWait( float cameraSeconds, float surfaceSeconds ) {
	return int( ( cameraSeconds > 0.0f ? cameraSeconds : surfaceSeconds ) * 1000.0f );
}

constexpr int PortalSpeed( bool multiplayer, int flags, int previous ) {
	// setCamera only writes frame on a rotation request. Cycling to an
	// unflagged camera in a campaign therefore keeps the old speed.
	if ( multiplayer && ( flags & 4 ) ) {
		return 0;
	}
	return flags & 1 ? 25 : flags & 2 ? 75 : multiplayer ? 0 : previous;
}

constexpr int PortalRoll( float degrees ) {
	return int( degrees / 360.0f * 256 );
}

constexpr float PortalRotation( int roll, int speed, bool swing, int time, float wave ) {
	if ( speed ) {
		return ( time / 1000.0f ) * speed;
	}
	// CG_Portal converts the camera's roll back to integer degrees.
	// SP never adds the small swing that MP applies without NOSWING.
	return int( roll / 256.0f * 360 ) + ( swing ? 4.0f * wave : 0.0f );
}
} // namespace jkx
