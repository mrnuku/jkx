#include "../../../src/game/jkx/sp/ai/MineMonsterPolicy.h"

struct mineRolls_t {
	float rolls[ 4 ];
	int	  next;

	constexpr float operator( )( ) {
		return rolls[ next++ ];
	}
};

constexpr bool MineBitesSP( ) {
	mineRolls_t				high   = { { 0.11f, 0.5f }, 0 };
	mineRolls_t				level  = { { 0.8f, 0.5f }, 0 };
	mineRolls_t				rare   = { { 0.1f, 0.5f, 0.6f, 0.81f }, 0 };
	mineRolls_t				common = { { 0.5f, 0.6f, 0.8f }, 0 };
	const jkx::mineAttack_t leap   = jkx::MineAttackSP( 11, high );
	const jkx::mineAttack_t second = jkx::MineAttackSP( 10, level );
	const jkx::mineAttack_t third  = jkx::MineAttackSP( 11, rare );
	const jkx::mineAttack_t first  = jkx::MineAttackSP( 0, common );
	return high.next == 2 && leap.duration == 1850 && leap.damage == 10 && leap.impact == 950 && level.next == 2 &&
		   second.duration == 1250 && second.damage == 5 && second.impact == 700 && rare.next == 4 &&
		   third.duration == 850 && third.damage == 10 && third.impact == 400 && common.next == 3 &&
		   first.duration == 850 && first.damage == 5 && first.impact == 450;
}

static_assert( MineBitesSP( ) );
static_assert( !jkx::MineSensePlayerSP( 256 * 256 ) && jkx::MineSensePlayerSP( 256 * 256 - 1 ) );
static_assert( !jkx::MineInterruptSP( 9 ) && jkx::MineInterruptSP( 10 ) );
static_assert( !jkx::MineAdvanceSP( 54 * 54, false, true ) && jkx::MineAdvanceSP( 54 * 54 + 1, false, true ) );
static_assert( jkx::MineAdvanceSP( 1, true, true ) && !jkx::MineAdvanceSP( 10000, false, false ) );
