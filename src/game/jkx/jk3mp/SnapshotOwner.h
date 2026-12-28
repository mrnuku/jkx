// Copyright (C) 2026 JKX
#pragma once
#include "SiegeAmmo.h"

namespace jkx {
// A class belongs to the team that admitted it at ClientSpawn. Userinfo
// may already name a different team or a pending class for the next life.
constexpr int SiegeOwnerJK3MP( int side, int slot ) {
	return side >= 1 && side <= 2 && slot >= 1 && slot <= 16 ? ( side - 1 ) * 16 + slot : 0;
}

struct siegeOwnerJK3MP_t {
	int side;
	int slot;
};

constexpr siegeOwnerJK3MP_t SiegeClassJK3MP( int owner ) {
	if ( owner < 1 || owner > 32 ) {
		return { };
	}
	return { ( owner - 1 ) / 16 + 1, ( owner - 1 ) % 16 + 1 };
}

// ClassForceRanksJK3MP always installs neutral alignment. Only an active
// class can reuse the dark-side bit to predict a carried item's forcelimit.
constexpr bool SiegeAlignmentBitJK3MP( int owner, int alignment, bool forceLimited ) {
	return SiegeClassJK3MP( owner ).slot ? forceLimited : alignment == 2;
}

constexpr bool SiegeForceLimitJK3MP( int owner, int alignment ) {
	return SiegeClassJK3MP( owner ).slot && alignment == 2;
}

// Each secondary reserve uses bits 0..5 for the count and bit 8 for the
// 511-round carry or EF_DOUBLE_AMMO. For unlimited ammo the original
// pair encoder sets bits 6..7 too, so XOR preserves both 255 and 511.
constexpr void PackSiegeReservesJK3MP( int ( &amounts )[ 5 ], int owner, bool doubled ) {
	for ( int i = 0; i < 2; ++i ) {
		const siegeAmmoPair_t pair = PackSiegeAmmo( amounts[ i ], amounts[ i + 2 ] );
		amounts[ i ]			   = pair.large;
		amounts[ i + 2 ]		   = pair.secondary;
	}
	amounts[ 4 ] = ( amounts[ 4 ] == -1 ? 255 : amounts[ 4 ] ) | ( doubled ? 256 : 0 );
	for ( int i = 0; i < 3; ++i ) {
		amounts[ i + 2 ] ^= ( ( owner >> ( 2 * i ) ) & 3 ) << 6;
	}
}

constexpr int UnpackSiegeReservesJK3MP( int ( &amounts )[ 5 ], bool &doubled ) {
	int owner = 0;
	for ( int i = 0; i < 3; ++i ) {
		int		 &secondary = amounts[ i + 2 ];
		const int original	= ( secondary & 63 ) == 63 ? 3 : 0;
		const int bits		= ( ( secondary >> 6 ) & 3 ) ^ original;
		owner |= bits << ( 2 * i );
		secondary ^= bits << 6;
	}
	doubled = ( amounts[ 4 ] & 256 ) != 0;
	amounts[ 4 ] &= 255;
	if ( amounts[ 4 ] == 255 ) {
		amounts[ 4 ] = -1;
	}
	for ( int i = 0; i < 2; ++i ) {
		const siegeAmmoPair_t pair = UnpackSiegeAmmo( amounts[ i ], amounts[ i + 2 ] );
		amounts[ i ]			   = pair.large;
		amounts[ i + 2 ]		   = pair.secondary;
	}
	return owner;
}
} // namespace jkx
