// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/MarkPolicy.h"

static_assert( !jkx::MarkOrder( false, "bs_cinematic" ) && !jkx::MarkOrder( true, "bs_advance_fight" ) );
static_assert( !jkx::MarkOrder( false, "bs_sleep" ) && !jkx::MarkOrder( true, "bs_flee" ) );
static_assert( !jkx::MarkAdvance( 0, false ) && !jkx::MarkAdvance( 999999, true ) );

constexpr bool MarkPodCount( ) {
	struct pod_t {
		int count;

		constexpr int GetInt( const char *key ) const {
			return jkx::NPCNameMatch( key, "count" ) ? count : 0;
		}

		constexpr void SetInt( const char *key, int value ) {
			if ( jkx::NPCNameMatch( key, "count" ) ) {
				count = value;
			}
		}
	};

	pod_t actor{ -1 };
	jkx::MarkPodLost( actor );
	if ( actor.count != 0 || jkx::MarkTerminalHit( true, actor.count, false, false ) ) {
		return false;
	}
	jkx::MarkPodLost( actor );
	return actor.count == 1 && jkx::MarkTerminalHit( true, actor.count, false, false );
}

static_assert( MarkPodCount( ) );
static_assert( jkx::MarkDamage( 7, false, false, true ) == 5 && jkx::MarkDamage( 7, true, false, true ) == 7 );
static_assert( jkx::MarkDamage( 4, false, true, false ) == 20 && jkx::MarkDamage( 4, true, true, false ) == 20 );

static_assert( !jkx::MarkRocket( false, false, 320 * 320 ) );
static_assert( jkx::MarkRocket( false, false, 320 * 320 + 1 ) );
static_assert( jkx::MarkRocket( true, false, 1 ) );
static_assert( !jkx::MarkRocket( false, true, 999999 ) );
static_assert( !jkx::MarkBurstPause( 2, 1 ) && jkx::MarkBurstPause( 3, 1 ) );
static_assert( !jkx::MarkBurstPause( 12, 2 ) && jkx::MarkBurstPause( 13, 2 ) );
static_assert( !jkx::MarkPartDestroyed( false, 40 ) && jkx::MarkPartDestroyed( false, 41 ) );
static_assert( !jkx::MarkTerminalHit( true, false, true, true ) );
static_assert( jkx::MarkTerminalHit( true, true, false, false ) );
static_assert( !jkx::MarkTerminalHit( false, true, true, false ) );
static_assert( jkx::MarkTerminalHit( false, false, true, true ) );
static_assert( !jkx::MarkPartDestroyed( true, 1 ) && jkx::MarkPartDestroyed( true, 2 ) );
static_assert( jkx::MarkAttack( jkx::markStance_t::UP, false, 1000, true, true ) == jkx::markAction_t::HUNT );
static_assert( jkx::MarkAttack( jkx::markStance_t::UP, true, 1000, true, true ) == jkx::markAction_t::LOWER );
static_assert( jkx::MarkAttack( jkx::markStance_t::DOWN, false, 1000, false, true ) == jkx::markAction_t::HOLD );
static_assert( jkx::MarkAttack( jkx::markStance_t::DOWN, true, 576, true, true ) == jkx::markAction_t::FIRE );
static_assert( jkx::MarkAttack( jkx::markStance_t::DOWN, true, 577, true, true ) == jkx::markAction_t::GET_UP );
// Losing sight while lowering waits out the down timer before reversing.
static_assert( jkx::MarkAttack( jkx::markStance_t::DROPPING, true, 577, true, true ) == jkx::markAction_t::DROP );
static_assert( jkx::MarkAttack( jkx::markStance_t::DROPPING, false, 577, false, true ) == jkx::markAction_t::HOLD );
static_assert( jkx::MarkAttack( jkx::markStance_t::DROPPING, false, 577, true, true ) == jkx::markAction_t::GET_UP );
static_assert( jkx::MarkAttack( jkx::markStance_t::RISING, false, 577, false, false ) == jkx::markAction_t::RISE );
static_assert( jkx::MarkBlasterAction( jkx::markAction_t::GET_UP, jkx::markStance_t::DOWN, false, true ) ==
			   jkx::markAction_t::HOLD );
static_assert( jkx::MarkBlasterAction( jkx::markAction_t::GET_UP, jkx::markStance_t::DOWN, true, true ) ==
			   jkx::markAction_t::FIRE );
static_assert( jkx::MarkBlasterAction( jkx::markAction_t::GET_UP, jkx::markStance_t::DOWN, true, false ) ==
			   jkx::markAction_t::HUNT );
static_assert( jkx::MarkBlasterAction( jkx::markAction_t::RISE, jkx::markStance_t::RISING, true, true ) ==
			   jkx::markAction_t::HOLD );
static_assert( jkx::MarkBlasterAction( jkx::markAction_t::FIRE, jkx::markStance_t::DOWN, true, false ) ==
			   jkx::markAction_t::HOLD );
