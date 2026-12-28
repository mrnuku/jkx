// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ForceRegen.h"
#include "src/game/jkx/jk3mp/SnapshotOwner.h"

namespace siegeCarrierFixture {
constexpr bool CarrierBit( ) {
	for ( int owner = 1; owner <= 32; ++owner ) {
		const bool limited	= jkx::SiegeAlignmentBitJK3MP( owner, 0, true );
		const bool released = jkx::SiegeAlignmentBitJK3MP( owner, 0, false );
		if ( !jkx::SiegeForceLimitJK3MP( owner, limited + 1 ) || jkx::SiegeForceLimitJK3MP( owner, released + 1 ) ) {
			return false;
		}
	}
	return true;
}

static_assert( CarrierBit( ) );
static_assert( !jkx::SiegeAlignmentBitJK3MP( 0, 1, true ) );
static_assert( jkx::SiegeAlignmentBitJK3MP( 0, 2, false ) );
static_assert( !jkx::SiegeForceLimitJK3MP( 0, 2 ) );
static_assert( !jkx::SiegeForceLimitJK3MP( 33, 2 ) );
static_assert( jkx::ForceRegenIntervalJK3MP( 200, false, 0, 0, true, true ) == 7000 );
static_assert( jkx::ForceRegenIntervalJK3MP( 200, false, 0, 0, true, false ) == 40 );
static_assert( jkx::ForceRegenIntervalJK3MP( 200, false, 0, 0, false, true ) == 7000 );
}
