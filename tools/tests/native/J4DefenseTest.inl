// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ai/JediDefense.h"

static_assert( jkx::JediBusyBypassSP( false, true ) && !jkx::JediBusyBypassSP( true, true ) );
static_assert( !jkx::JediBusyBypassSP( false, false ) );
static_assert( !jkx::JediSaberBusy( false, 300, true, true, false ) );
static_assert( jkx::JediSaberBusy( false, 301, false, true, false ) );
static_assert( jkx::JediEvadeRollJK3( false, false, 3000.0f ) );
static_assert( !jkx::JediEvadeRollJK3( false, false, 2999.0f ) );
static_assert( !jkx::JediEvadeRollJK3( false, true, 4000.0f ) );
static_assert( jkx::JediEvadeRollJK3( true, true, 1.0f ) );
static_assert( !jkx::JediShortDodgeSP( jk2::RANK_LT_COMM, false ) );
static_assert( jkx::JediShortDodgeSP( jk2::RANK_COMMANDER, false ) );
static_assert( !jkx::JediShortDodgeSP( jk2::RANK_COMMANDER, true ) );
static_assert( jkx::JediCanAcrobatSP( false, true, 100, 100 ) );
static_assert( !jkx::JediCanAcrobatSP( true, false, 100, 100 ) );
static_assert( !jkx::JediCanAcrobatSP( true, true, 100, 101 ) );
static_assert( jkx::JediCanAcrobatSP( true, false, 100, 101 ) );

static constexpr bool CheckOutcastRealisticParry( ) {
	struct highRoll_t {
		constexpr int operator( )( int bound ) const {
			return bound - 1;
		}
	};

	highRoll_t draw;
	return jk2::JediReCalcParryTime( draw, 2, jk2::RANK_COMMANDER, false ) == 150 &&
		   jk2::JediReCalcParryTime( draw, 2, jk2::RANK_COMMANDER, false, jk2::jediDefense_t::PARRY, 0, false, true ) ==
			   100 &&
		   jk2::JediReCalcParryTime( draw, 1, jk2::RANK_COMMANDER, true, jk2::jediDefense_t::PARRY, 0, false, true ) ==
			   150 &&
		   jk2::JediReCalcParryTime( draw, 0, jk2::RANK_COMMANDER, false, jk2::jediDefense_t::DUCK_PARRY, 0, false,
									 true ) == 600 &&
		   jk2::JediReCalcParryTime( draw, 2, jk2::RANK_COMMANDER, true, jk2::jediDefense_t::DODGE, 777, false,
									 true ) == 777;
}

static_assert( CheckOutcastRealisticParry( ) );
