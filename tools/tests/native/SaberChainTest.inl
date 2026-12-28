// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/SaberChain.h"

static_assert( jkx::SaberSwingEventMP( false, jkx::LS_READY, jkx::LS_A_T2B, false ) );
static_assert( !jkx::SaberSwingEventMP( false, jkx::LS_READY, jkx::LS_S_T2B, false ) );
static_assert( !jkx::SaberSwingEventMP( true, jkx::LS_READY, jkx::LS_KICK_L, true ) );
static_assert( !jkx::SaberSwingEventMP( true, jkx::LS_READY, jkx::LS_KICK_F_AIR, true ) );
static_assert( jkx::SaberSwingEventMP( true, jkx::LS_READY, jkx::LS_KICK_BF, false ) );
static_assert( !jkx::SaberSwingEventMP( true, jkx::LS_KICK_BF, jkx::LS_KICK_BF, true ) );
static_assert( jkx::SaberSwingEventMP( false, jkx::LS_READY, jkx::LS_S_T2B, true ) );

static_assert( jkx::StrongChainMomentum( 2, 215 ) && !jkx::StrongChainMomentum( 2, 180 ) );
static_assert( jkx::SaberChainAngle( jkx::SABER_BR, jkx::SABER_L ) == 215 );
static_assert( jkx::AttackChainCountMP( 16, jkx::LS_A_T2B, true ) == 16 );
static_assert( jkx::AttackChainCountMP( 1, jkx::LS_A_FLIP_STAB, false ) == 2 );
static_assert( jkx::AttackChainCountMP( 1, jkx::LS_A_FLIP_STAB, true ) == 0 );

static jkx::saberMoveName_t TestSaberSuccessorMP( bool academy, int style, int count, bool mounted,
												  jkx::saberMoveName_t current, bool held,
												  jkx::saberMoveName_t requested, unsigned seed ) {
	return jkx::SaberSuccessorMP( academy, style, count, mounted, current, held, requested, seed );
}

static bool CheckSaberChains( ) {
	using namespace jkx;
	for ( int i = 0; i < 2; ++i ) {
		const bool academy = i != 0;
		for ( int cut = LS_A_TL2BR; cut <= LS_A_T2B; ++cut ) {
			const saberMoveName_t strike = static_cast<saberMoveName_t>( cut );
			const saberMoveName_t start	 = static_cast<saberMoveName_t>( LS_S_TL2BR + cut - LS_A_TL2BR );
			if ( TestSaberSuccessorMP( academy, 1, 0, false, LS_READY, true, strike, 13 ) != start ||
				 TestSaberSuccessorMP( academy, 1, 0, false, start, false, LS_NONE, 14 ) != strike ||
				 TestSaberSuccessorMP( academy, 1, 1, false, strike, false, LS_NONE, 15 ) !=
					 LS_R_TL2BR + cut - LS_A_TL2BR ) {
				return false;
			}
		}
		if ( TestSaberSuccessorMP( academy, 1, 1, false, LS_D1_B_, false, LS_NONE, 42 ) != LS_READY ||
			 TestSaberSuccessorMP( academy, 2, 1, false, LS_PARRY_UR, true, LS_NONE, 42 ) !=
				 ( academy ? LS_A_TL2BR : LS_A_TR2BL ) ) {
			return false;
		}
	}
	return TestSaberSuccessorMP( false, 3, 1, false, LS_A_T2B, true, LS_A_T2B, 10 ) == LS_R_T2B &&
		   TestSaberSuccessorMP( true, 3, 1, false, LS_A_T2B, true, LS_A_T2B, 10 ) == LS_T1_BR_T_ &&
		   TestSaberSuccessorMP( true, 7, 1, true, LS_A_T2B, true, LS_A_T2B, 10 ) == LS_R_T2B &&
		   TestSaberSuccessorMP( true, 7, 1, false, LS_H1_TR, true, LS_A_T2B, 10 ) == LS_READY;
}
