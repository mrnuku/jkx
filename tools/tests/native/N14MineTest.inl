// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/MineMonsterPolicy.h"

struct mineRolls_t {
	float rolls[ 4 ];
	int	  next;

	constexpr float operator( )( ) {
		return rolls[ next++ ];
	}
};

constexpr bool MineBites( ) {
	mineRolls_t				high   = { { 0.11f, 0.5f }, 0 };
	mineRolls_t				level  = { { 0.8f, 0.5f }, 0 };
	mineRolls_t				rare   = { { 0.1f, 0.5f, 0.6f, 0.81f }, 0 };
	mineRolls_t				common = { { 0.5f, 0.6f, 0.8f }, 0 };
	const jkx::mineAttack_t leap   = jkx::MineAttack( 11, high );
	const jkx::mineAttack_t second = jkx::MineAttack( 10, level );
	const jkx::mineAttack_t third  = jkx::MineAttack( 11, rare );
	const jkx::mineAttack_t first  = jkx::MineAttack( 0, common );
	return high.next == 2 && leap.duration == 1850 && leap.damage == 10 && leap.impact == 950 && level.next == 2 &&
		   second.duration == 1250 && second.damage == 5 && second.impact == 700 && rare.next == 4 &&
		   third.duration == 850 && third.damage == 10 && third.impact == 400 && common.next == 3 &&
		   first.duration == 850 && first.damage == 5 && first.impact == 450;
}

static_assert( MineBites( ) );
static_assert( !jkx::MineSensePlayer( 256 * 256 ) && jkx::MineSensePlayer( 256 * 256 - 1 ) );
static_assert( !jkx::MinePainDuration( 9 ) && jkx::MinePainDuration( 10 ) );
static_assert( !jkx::MineAdvance( 54 * 54, false, true ) && jkx::MineAdvance( 54 * 54 + 1, false, true ) );
static_assert( jkx::MineAdvance( 1, true, true ) && !jkx::MineAdvance( 10000, false, false ) );
