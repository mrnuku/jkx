// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/JediForce.h"

static_assert( !jkx::JediPowerHeldJK3MP( true, 1 ) );
static_assert( jkx::JediPowerHeldJK3MP( true, 2 ) );
static_assert( !jkx::JediPowerHeldJK3MP( false, 3 ) );
static_assert( !jkx::JediWoundedJK3MP( 75, 100 ) );
static_assert( jkx::JediWoundedJK3MP( 74, 100 ) );
static_assert( jkx::JediRecoveringRageJK3MP( 0 ) == 0 );
static_assert( jkx::JediRecoveringRageJK3MP( 1 ) == -1 );
static_assert( jkx::JediRecoveringRageJK3MP( 32767 ) == -1 );
static_assert( jkx::JediSpeedScaleJK3MP( false, false, true, false, true, true ) == 1.7f );
static_assert( jkx::JediSpeedScaleJK3MP( false, false, false, false, true, true ) == 1.3f );
static_assert( jkx::JediSpeedScaleJK3MP( false, false, false, false, false, true ) == 0.75f );
static_assert( jkx::JediSpeedScaleJK3MP( true, true, false, false, false, false ) == 0.75f * 0.4f );
static_assert( jkx::JediSpeedScaleJK3MP( false, false, true, true, false, false ) == 1.7f * 0.8f );

struct jediSpeedDrawMP_t {
	int bound = 0;

	constexpr int operator( )( int count ) {
		bound = count;
		return 0;
	}
};

static constexpr bool CheckJediSpeedMP( ) {
	jediSpeedDrawMP_t draw;
	return !jkx::JediMatchSpeedJK3MP( draw, jk2::RANK_COMMANDER, 0, false, true, true, false ) && draw.bound == 0 &&
		   jkx::JediMatchSpeedJK3MP( draw, jk2::RANK_CIVILIAN, 0, true, false, true, false ) && draw.bound == 2 &&
		   !jkx::JediMatchSpeedJK3MP( draw, jk2::RANK_COMMANDER, 1, false, false, true, true ) &&
		   draw.bound == jk2::RANK_CAPTAIN - jk2::RANK_CREWMAN + 1;
}

static_assert( CheckJediSpeedMP( ) );
