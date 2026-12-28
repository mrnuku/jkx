// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/SaberGuard.h"
#include "src/game/jkx/jk3mp/SaberLock.h"

namespace {
using namespace jkx;

constexpr bool CheckDuelReleases( ) {
	for ( int first = 0; first < 3; ++first ) {
		for ( int second = 0; second < 3; ++second ) {
			for ( int top = 0; top < 2; ++top ) {
				const int base		= PairedPoseJK3MP( first, second, top != 0, false );
				const int alternate = PairedPoseJK3MP( first, second, top != 0, true );
				const int group		= ( base - 1 ) / 2;
				if ( group / 6 != first || group / 2 % 3 != second || group % 2 != top || base + 1 != alternate ||
					 alternate > 36 ) {
					return false;
				}
				for ( int result = 0; result < 4; ++result ) {
					const bool win	   = ( result & 1 ) != 0;
					const bool special = ( result & 2 ) != 0;
					const int  code	   = ReleasePoseJK3MP( base, 1, win, special, true );
					if ( code != ReleasePoseJK3MP( alternate, 1, win, special, true ) ||
						 code != 12 + group * 4 + result ||
						 ReleaseHoldJK3MP( code ) != ( group >= 2 && special && !win ? 250 : 0 ) ||
						 DuelFallMP( code ) ) {
						return false;
					}
				}
			}
		}
	}
	return true;
}

static_assert( CheckDuelReleases( ) );
static_assert( !SuperBreakJK3MP( 0, 0 ) && SuperBreakJK3MP( 0, 1 ) && SuperBreakJK3MP( 1, 0 ) );
static_assert( ReleasePoseJK3MP( 0, LOCK_BF1, true, false, false ) == 9 );
static_assert( ReleasePoseJK3MP( 0, LOCK_CW, true, false, true ) == LOCK_CW );
static_assert( ReleasePoseJK3MP( 0, LOCK_CCW, false, false, true ) == 11 );
static_assert( ReleasePoseJK3MP( 0, LOCK_CW, true, true, true ) == 15 );
static_assert( ReleasePoseJK3MP( 0, LOCK_BF2, false, true, true ) == 18 );
static_assert( SaberDisarmMP( false, false, true, 1300, 1000, true ) );
static_assert( !SaberDisarmMP( false, true, true, 1300, 1000, true ) );
static_assert( !SaberDisarmMP( false, false, false, 1300, 1000, true ) );
static_assert( SaberRateJK3MP( LS_NONE, 1, 0, true, 120, 100, 0, true, 1 ) == 2.5f );
static_assert( SaberRateJK3MP( LS_SPINATTACK, 1, 3, false, 120, 100, 0, false, 1 ) == 20.0f );
static_assert( SaberRateJK3MP( LS_A_T2B, 1, 3, true, 120, 100, 0, false, 2 ) == 25.0f );
static_assert( SaberRateJK3MP( LS_NONE, 1, 0, false, 100, 100, 0, true, 3 ) == 0.0f );
}
