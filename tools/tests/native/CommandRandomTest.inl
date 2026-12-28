// Copyright (C) 2026 JKX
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

// Compare replay and the authority against Q_random's fractional result
// for every low word, including commands with unrelated upper bits.
static bool CheckReplayDrawsMP( ) {
	for ( int clock = 0; clock < 65536; ++clock ) {
		jkx::commandRandomMP_t cursor;
		for ( int pass = 0; pass < 2; ++pass ) {
			const int time = 0x13450000 + clock;
			cursor.Begin( time );
			unsigned reference = static_cast<unsigned>( time );
			for ( int upper = 2; upper <= 100; ++upper ) {
				reference			 = reference * 69069u + 1u;
				const float fraction = float( reference & 65535u ) / 65536.0f;
				const int	expected = 1 + int( fraction * ( upper - 1 ) );
				if ( jkx::ChainDrawMP( cursor.Seed( time ), 1, upper ) != expected || cursor.seed != reference ) {
					return false;
				}
			}
		}
	}
	return true;
}

static bool CheckCommandRandomMP( ) {
	using namespace jkx;
	if ( !CheckReplayDrawsMP( ) ) {
		return false;
	}
	unsigned seed = 100;
	if ( SaberSuccessorMP( false, 2, 0, false, LS_READY, true, LS_NONE, seed ) != LS_S_L2R || seed != 311375314u ||
		 AttackBounceMP( false, LS_A_R2L, true, 0, -1, seed ) != transitionMove[ SABER_R ][ SABER_TL ] ||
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
