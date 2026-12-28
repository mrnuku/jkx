// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3/vehicle/FighterDeath.h"

// The same hull can reach its deadline either still responsive or spiralling.
static_assert( jkx::FighterHealthJK3SP( 100, 100, 50 ) == 100 );
static_assert( jkx::FighterHealthJK3SP( 100, 50, 50 ) == 50 );
static_assert( jkx::FighterHealthJK3SP( 50, 0, 0 ) == 50 );
static_assert( jkx::FighterHealthJK3SP( 50, 0, 50 ) == 0 );
static_assert( jkx::FighterHealthJK3SP( 100, 100, 101 ) == 0 );
static_assert( jkx::FighterHealthJK3SP( 100, 5, 96 ) == 4 );

constexpr bool TestFighterDeathJK3( ) {
	float pitch = 60.0f;
	float yaw	= 0.0f;
	float roll	= -176.0f;
	jkx::FighterDeathJK3( 6, 1, false, pitch, yaw, roll );
	if ( pitch != 60 || yaw != -1 || roll != 180 ) {
		return false;
	}
	jkx::FighterDeathJK3( 5, 1, false, pitch, yaw, roll );
	if ( pitch != 60 || yaw != 0 || roll <= -176.01f || roll > -176 ) {
		return false;
	}
	jkx::FighterDeathJK3( 2, 1, false, pitch, yaw, roll );
	if ( pitch != -60 ) {
		return false;
	}
	jkx::FighterDeathJK3( 2, 0.5f, false, pitch, yaw, roll );
	if ( pitch != -60.5f || yaw != -1.5f ) {
		return false;
	}
	// Only the alternate arena pilot control scheme lifts the pitch limit.
	pitch = 60;
	jkx::FighterDeathJK3( 3, 1, true, pitch, yaw, roll );
	if ( pitch != 61 ) {
		return false;
	}
	jkx::FighterDeathJK3( 4, 1, true, pitch, yaw, roll );
	return pitch == 60;
}

static_assert( TestFighterDeathJK3( ) );
