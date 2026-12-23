#include "src/game/jkx/mp/SaberChain.h"

constexpr bool CheckCommandReplayMP( ) {
	jkx::commandRandomMP_t cursor;
	for ( int pass = 0; pass < 2; ++pass ) {
		cursor.Begin( 100 );
		if ( jkx::ChainDrawMP( cursor.Seed( 100 ), 0, 1 ) != 0 || cursor.seed != 6906901u ||
			 jkx::NeutralCommandJK2MP( cursor.Seed( 100 ) ) != jkx::LS_A_L2R || cursor.seed != 311375314u ) {
			return false;
		}
	}
	return jkx::SaberPainDrawJK3MP( cursor.Seed( 1 ), true ) == 52 && cursor.seed == 475628535u &&
		   jkx::SaberPainDrawJK3MP( cursor.Seed( 100 ), false ) == 0 && cursor.seed == 6906901u;
}

static_assert( CheckCommandReplayMP( ) );

static bool CheckCommandRandomMP( ) {
	using namespace jkx;
	unsigned seed = 100;
	if ( SaberSuccessorMP( false, 2, 0, false, LS_READY, true, LS_NONE, seed ) != LS_S_L2R ||
		 seed != 311375314u || AttackBounceMP( false, LS_A_R2L, true, 0, -1, seed ) != transitionMove[ SABER_R ][ SABER_TL ] ||
		 seed != 1480311595u ) {
		return false;
	}
	// Two consecutive BR results must both be discarded. Academy first
	// enters its bounce pose, consuming no quadrant draw at this contact.
	seed = 0;
	if ( AttackBounceMP( true, LS_A_BR2TL, true, -1, -1, seed ) != SaberBounceForAttack( SABER_BR ) || seed != 0 ||
		 AttackBounceMP( false, LS_A_BR2TL, true, -1, -1, seed ) != transitionMove[ SABER_BR ][ SABER_T ] ||
		 seed != 475628535u ) {
		return false;
	}
	seed = 100;
	SaberSuccessorMP( true, 2, 1, false, LS_A_T2B, true, LS_A_T2B, seed );
	return seed == 311375314u;
}
