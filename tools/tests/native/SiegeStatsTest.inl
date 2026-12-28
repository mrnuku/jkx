// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/SiegeStats.h"

static constexpr bool SiegeStatsTimingJK3MP( ) {
	int next = 0;
	return !jkx::SiegeStatsDueJK3MP( 0, next ) && jkx::SiegeStatsDueJK3MP( 1, next ) &&
		   !jkx::SiegeStatsDueJK3MP( 1001, next ) && jkx::SiegeStatsDueJK3MP( 1002, next );
}

static constexpr bool SiegeStatsLifetimeJK3MP( ) {
	jkx::siegeStatsJK3MP_t sample = { 41, 3, 50, 100, 301 };
	sample.Receive( 99, 1, 300 );
	if ( sample.Current( 99, 41, 3, 1 ) ) {
		return false;
	}
	sample.Receive( 100, 1, 600 );
	if ( !sample.Current( 10100, 41, 3, 1 ) || sample.Current( 10101, 41, 3, 1 ) || sample.Current( 99, 41, 3, 1 ) ||
		 sample.Current( 100, 41, 3, 5 ) || sample.Current( 100, 42, 3, 1 ) || sample.Current( 100, 41, 4, 1 ) ) {
		return false;
	}
	sample.ammo = -1;
	sample.Receive( 101, 2, 0 );
	return !sample.Current( 101, 41, 3, 2 );
}

static_assert( SiegeStatsTimingJK3MP( ) );
static_assert( SiegeStatsLifetimeJK3MP( ) );
static_assert( jkx::SiegeStatsViewerJK3MP( 1, 1, true ) );
static_assert( !jkx::SiegeStatsViewerJK3MP( 2, 1, true ) );
static_assert( !jkx::SiegeStatsViewerJK3MP( 2, 2, false ) );
static_assert( !jkx::SiegeStatsViewerJK3MP( 0, 0, true ) );
static_assert( jkx::SiegeStatsPeerJK3MP( false, false, true, true ) );
static_assert( !jkx::SiegeStatsPeerJK3MP( true, false, true, true ) );
static_assert( !jkx::SiegeStatsPeerJK3MP( false, true, true, true ) );
static_assert( !jkx::SiegeStatsPeerJK3MP( false, false, false, true ) );
static_assert( !jkx::SiegeStatsPeerJK3MP( false, false, true, false ) );
static_assert( jkx::SiegeBarWidthJK3MP( 0, 0 ) == 50.0f );
static_assert( jkx::SiegeBarWidthJK3MP( 0, 300 ) == 0.0f );
static_assert( jkx::SiegeBarWidthJK3MP( 150, 600 ) == 12.5f );
static_assert( jkx::SiegeBarWidthJK3MP( 125, 100 ) == 50.0f );
