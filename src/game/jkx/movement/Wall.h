// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr float WallRunSpeed( int forward ) {
	return forward < 0 ? 100.0f : forward > 0 ? 250.0f : 175.0f;
}

constexpr bool WallRunSurfaceJK3( float normalZ ) {
	return normalZ >= 0.0f && normalZ <= 0.4f;
}

// Grounded PM_CheckJump accepts a client contact regardless of approach
// angle. Academy also checks the wall slope before committing a run, not a flip.
constexpr bool WallJumpContactMP( bool academy, bool run, bool client, float alignment, float normalZ ) {
	return ( client || alignment > 0.7f ) && ( !academy || !run || WallRunSurfaceJK3( normalZ ) );
}

constexpr bool WallRunBlockedJK3( float fraction, float dot ) {
	// Only a head-on obstruction stops the run. Let glancing turns continue.
	return fraction < 1.0f && dot <= -0.999f;
}

constexpr bool GrabSurfaceJK3( float normalZ ) {
	return normalZ >= -0.2f && normalZ <= 0.2f;
}

constexpr bool GrabWallJK3( float normalZ, float alignment, bool actor, float approach ) {
	return GrabSurfaceJK3( normalZ ) && ( actor || alignment > 0.7f ) && approach < 1.0f;
}

constexpr bool HoldWallJK3( int remaining, float fraction, float normalZ ) {
	return remaining > 100 && fraction < 1.0f && GrabSurfaceJK3( normalZ );
}

constexpr bool CrestJK3( float wallFraction, float floorFraction, float normalZ ) {
	return wallFraction > 0.5f && floorFraction > 0.0f && floorFraction < 1.0f && normalZ > 0.7f;
}
} // namespace jkx
