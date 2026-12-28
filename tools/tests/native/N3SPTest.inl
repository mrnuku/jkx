// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/ai/NavigationJump.h"

static_assert( jkx::JumpCheckMaxJK3( true ) == 3000 && jkx::JumpCheckMaxJK3( false ) == 2000 );
static_assert( jkx::JumpInRangeJK3( 750, -450, false, false ) );
static_assert( !jkx::JumpInRangeJK3( 750, -401, true, false ) );
static_assert( jkx::JumpInRangeJK3( 750, -400, true, false ) );
static_assert( !jkx::JumpInRangeJK3( 751, 0, true, false ) );
static_assert( jkx::JumpInRangeJK3( 1200, -1000, false, true ) );
static_assert( jkx::JumpInRangeJK3( 400, -256, true, false, true ) );
static_assert( !jkx::JumpInRangeJK3( 401, -256, true, false, true ) );
static_assert( !jkx::ForceJumpRangeJK3( 128, 0 ) && jkx::ForceJumpRangeJK3( 128, -1 ) );
static_assert( jkx::JumpSideJK3( 7 ) == 0 && jkx::JumpSideJK3( 0 ) == 1 );
static_assert( jkx::JumpOffsetXJK3( 7 ) == 1 && jkx::JumpOffsetYJK3( 7 ) == -1 );
static_assert( jkx::JumpOffsetXJK3( 2 ) == 0 && jkx::JumpOffsetYJK3( 2 ) == 1 );
static_assert( !jkx::JumpLandedSP( true, true ) && jkx::JumpLandedSP( true, false ) );

static constexpr bool TestJumpArcJK3( ) {
	jkx::jumpArcJK3_t arc( 280 );
	return arc.speed == 280 && arc.Next( 1 ) && arc.speed == 230 && arc.Next( 2 ) && arc.speed == 330 &&
		   arc.Next( 3 ) && arc.speed == 180 && !arc.Next( 10 );
}

static_assert( TestJumpArcJK3( ) );
static_assert( jkx::jumpArcJK3_t( 800 ).speed == 500 && jkx::jumpArcJK3_t( 4 ).speed == 30 );
