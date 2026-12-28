// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/SaberPressure.h"

namespace {
static_assert( jkx::LockPushHitsMP( 0 ) == 0 && jkx::LockPushHitsMP( 1 ) == 2 );
static_assert( jkx::LockPushHitsMP( 3 ) == 6 && jkx::LockPushHitsMP( 4 ) == 0 );
static_assert( jkx::LockTapJK3MP( 1, 0, false, 0, 0 ) == 1 );
static_assert( jkx::LockTapJK3MP( 2, 0, false, 0, 0 ) == 2 );
static_assert( jkx::LockTapJK3MP( 3, 0, false, 0, 0 ) == 3 );
static_assert( jkx::LockTapJK3MP( 4, 0, true, 0, 0 ) == 2 );
static_assert( jkx::LockTapJK3MP( 5, 0, false, 0, 0 ) == 2 );
static_assert( jkx::LockTapJK3MP( 6, 0, false, 1, 2 ) == 5 );
static_assert( jkx::LockTapJK3MP( 7, 0, false, 1, 0 ) == 3 );
static_assert( jkx::LockTapJK3MP( 1, 3, false, -1, 0 ) == 3 );
static_assert( jkx::BankLockTapJK3MP( 1, -3, false, 0 ) == -2 );
static_assert( jkx::BankLockTapJK3MP( 1, -3, true, 1 ) == 0 );
static_assert( jkx::BankLockTapJK3MP( 1, 3, true, 2 ) == 6 );

constexpr bool LockReplayMP( ) {
	const int taps[] = { 110, 140 };
	// A single medium tap advances twice without another press.
	if ( jkx::PredictLockFrameJK3MP( true, 30, 10, 0, 2, 2, taps, 2, 130, 200, 100, 10, 0, 0, false ) != 16 ) {
		return false;
	}
	// The snapshot already contains the first tap. Its pending second
	// advance and the replayed Push run before the next rising edge.
	if ( jkx::PredictLockFrameJK3MP( false, 30, 24, 1, 2, 2, taps + 1, 1, 140, 200, 110, 10, 130, 2, true ) != 15 ) {
		return false;
	}
	return jkx::PredictLockFrameJK3MP( false, 30, 2, 1, 3, 0, nullptr, 0, 110, 200, 100, 10, 0, 0, false ) == 1 &&
		   jkx::PredictLockFrameJK3MP( true, 30, 28, 1, 3, 0, nullptr, 0, 110, 200, 100, 10, 0, 0, false ) == 29 &&
		   jkx::PredictLockFrameJK3MP( true, 30, 10, 1, 3, 0, nullptr, 0, 110, 110, 100, 10, 0, 0, false ) == 10;
}

static_assert( LockReplayMP( ) );
}
