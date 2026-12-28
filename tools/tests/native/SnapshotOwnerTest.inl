// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/SnapshotOwner.h"

static_assert( jkx::SiegeOwnerJK3MP( 0, 1 ) == 0 );
static_assert( jkx::SiegeOwnerJK3MP( 1, 0 ) == 0 );
static_assert( jkx::SiegeOwnerJK3MP( 2, 17 ) == 0 );
static_assert( jkx::SiegeOwnerJK3MP( 1, 16 ) == 16 );
static_assert( jkx::SiegeOwnerJK3MP( 2, 1 ) == 17 );
static_assert( jkx::SiegeClassJK3MP( 33 ).slot == 0 );
static_assert( jkx::SiegeClassJK3MP( 63 ).side == 0 );

static bool CheckSnapshotOwnerMP( ) {
	for ( int owner = 0; owner <= 32; ++owner ) {
		const jkx::siegeOwnerJK3MP_t decoded = jkx::SiegeClassJK3MP( owner );
		if ( jkx::SiegeOwnerJK3MP( decoded.side, decoded.slot ) != owner ) {
			return false;
		}
		for ( int large = -1; large <= 600; ++large ) {
			for ( int secondary = -1; secondary <= 50; ++secondary ) {
				int		   amounts[] = { large, 599 - large, secondary, 49 - secondary, secondary };
				const bool doubled	 = ( large & 1 ) != 0;
				jkx::PackSiegeReservesJK3MP( amounts, owner, doubled );
				for ( int value : amounts ) {
					if ( value < 0 || value > 511 ) {
						return false;
					}
				}
				bool extra = false;
				if ( jkx::UnpackSiegeReservesJK3MP( amounts, extra ) != owner || extra != doubled ||
					 amounts[ 0 ] != large || amounts[ 1 ] != 599 - large || amounts[ 2 ] != secondary ||
					 amounts[ 3 ] != 49 - secondary || amounts[ 4 ] != secondary ) {
					return false;
				}
			}
		}
	}
	return true;
}
