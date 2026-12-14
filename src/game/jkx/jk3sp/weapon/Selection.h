#pragma once
#include "../../weapon/WeaponIdentity.h"

namespace jkx {
// CG_WeaponSelectable and SetWeaponSelectTime use the start of the selector,
// not the instant the lowered weapon changes hands.
constexpr bool SelectionReadyJK3( int now, int selected, bool saber ) {
	return now - selected >= ( saber ? 500 : 200 );
}

constexpr int SelectionTimeJK3( int now, int inventoryEnd, int forceEnd ) {
	return now + ( inventoryEnd > now || forceEnd > now ? 130 : 0 );
}

// CG_NextWeapon_f and CG_PrevWeapon_f are asymmetric. Reverse may visit
// baton and melee. Forward wraps from the det pack straight to the saber.
inline int CycleWeaponJK3( int current, bool next ) {
	if ( next ) {
		switch ( current ) {
			case 8:
				return 13;
			case 13:
				return 9;
			case 12:
				return 1;
			default:
				return current < 1 || current >= 17 ? 1 : current + 1;
		}
	}
	switch ( current ) {
		case 9:
			return 13;
		case 13:
			return 8;
		case 14:
			return 12;
		default:
			return current <= 1 || current > 18 ? 17 : current - 1;
	}
}

inline int WeaponNumberJK3( weapon_t weapon ) {
	for ( int number = 1; number <= 18; ++number ) {
		if ( weapon != weapon_t::WP_NONE && WeaponFromRetail( number, true ) == weapon ) {
			return number;
		}
	}
	return 0;
}
}
