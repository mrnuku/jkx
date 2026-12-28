// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// EjectAll compiles direct rider damage only in the arena game.
constexpr bool KillEjectedRiderJK3( bool multiplayer, bool immediate, bool killRiderOnDeath ) {
	return multiplayer && ( immediate || killRiderOnDeath );
}

// The board lock belongs to the vehicle. An already seated fighter
// passenger cannot bypass it by taking a different position.
constexpr bool BoardingBusyJK3( int now, int until, bool bucking ) {
	return bucking || now < until;
}

enum class ejectSide_t {
	Left,
	Right,
	Front,
	Rear,
	Top
};

// VEH_TryEject's bottom case supplies no vector. Wrap to left after top.
constexpr ejectSide_t EjectSideJK3( ejectSide_t first, int attempt ) {
	return static_cast<ejectSide_t>( ( int( first ) + attempt ) % 5 );
}

// G_ValidateBoard uses the right vector. Q4 axis 1 points left.
constexpr const char *BoardingAnimJK3( bool animal, float rightDot ) {
	if ( rightDot >= 0.5f ) {
		return animal ? "BOTH_VT_MOUNT_R" : "BOTH_VS_MOUNT_R";
	}
	if ( rightDot <= -0.5f ) {
		return animal ? "BOTH_VT_MOUNT_L" : "BOTH_VS_MOUNT_L";
	}
	return animal ? "BOTH_VT_MOUNT_B" : "BOTH_VS_MOUNTJUMP_L";
}

constexpr int BoardingDurationJK3( bool animal, int length ) {
	return length * ( animal ? 7 : 4 ) / 10;
}
} // namespace jkx
