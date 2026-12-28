// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ai/JediPower.h"
#include "../../../src/game/jkx/jk3sp/ai/JediTactics.h"

static_assert( jkx::JediPowerScale( jk2::RANK_CIVILIAN, false ) == 0 );
static_assert( jkx::JediPowerScale( jk2::RANK_ENSIGN, false ) == 2 );
static_assert( jkx::JediPowerScale( jk2::RANK_LT_JG, false ) == 5 );
static_assert( jkx::JediPowerScale( jk2::RANK_LT_JG, true ) == 1 );
static_assert( jkx::JediPowerScaleJK3( jk2::RANK_LT, 0, true, true, true ) == 4 );
static_assert( jkx::JediPowerScaleJK3( jk2::RANK_LT, 1, false, true, true ) == 6 );
static_assert( jkx::JediPowerCandidateSP( false, 1, 1, 0, true ) );
static_assert( !jkx::JediPowerCandidateSP( true, 1, 1, 0, false ) );
static_assert( !jkx::JediPowerCandidateSP( true, 20, 20, 1, true ) );
static_assert( !jkx::JediPowerCandidateSP( false, 14, 15, 3, false ) );
static_assert( jkx::JediPowerCandidateSP( true, 15, 15, 1, false ) );
static_assert( !jkx::JediThrowOptionSP( false, false, jk2::RANK_ENSIGN, true ) );
static_assert( jkx::JediThrowOptionSP( true, false, jk2::RANK_ENSIGN, true ) );
static_assert( !jkx::JediThrowOptionSP( true, true, jk2::RANK_CAPTAIN, false ) );
static_assert( jkx::JediThrowOptionSP( false, false, jk2::RANK_LT_JG, false ) );
static_assert( !jkx::JediRushGripSP( true, true, 200, true ) && jkx::JediRushGripSP( true, true, 201, true ) );
static_assert( !jkx::JediRushGripSP( false, true, 250, false ) && !jkx::JediRushGripSP( true, false, 250, false ) );
static_assert( !jkx::JediCanDrainCloseJK3( 75, 100, false, 3, 100 ) );
static_assert( jkx::JediCanDrainCloseJK3( 74, 100, false, 1, 20 ) );
static_assert( jkx::JediCanDrainCloseJK3( 100, 100, true, 1, 20 ) );
static_assert( !jkx::JediCanDrainCloseJK3( 74, 100, false, 3, 19 ) );
static_assert( jkx::JediSuppressAttackSP( false, false, true, 2 ) &&
			   !jkx::JediSuppressAttackSP( false, false, true, 3 ) );

struct j6PowerDraw_t {
	int count = 0;

	constexpr int operator( )( int bound ) {
		++count;
		return bound == 101 ? 100 : 0;
	}
};

constexpr bool CheckJediPowerOpportunity( ) {
	j6PowerDraw_t draw;
	return !jk2::JediRangedOpportunity( draw, 100, 1, false, true ) && draw.count == 1 &&
		   jk2::JediRangedOpportunity( draw, 100, 1, false, true, true ) && draw.count == 4 &&
		   jk2::JediRangedOpportunity( draw, 100, 1, true, true, true ) && draw.count == 6;
}

static_assert( CheckJediPowerOpportunity( ) );
