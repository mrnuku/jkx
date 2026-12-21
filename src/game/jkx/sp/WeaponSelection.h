#pragma once

#include "../jk3sp/weapon/Selection.h"

namespace jkx {
// PM_WeaponLightsaber owns its own move transitions. For the other
// weapons only firing commits a positive cooldown, not holding a charge.
constexpr bool WeaponChangeReadySP( int now, int nextAttack, bool saber ) {
	return saber || now >= nextAttack;
}

// Raven's cycle debounce gives the skeletal model time to switch. A
// newly selected saber stays up for at least half a second.
constexpr bool SelectionReadySP( int now, int selected, bool saber ) {
	return now - selected >= ( saber ? 500 : 200 );
}

constexpr int SelectionTimeSP( int now, int inventoryEnd, int forceEnd ) {
	return now + ( inventoryEnd > now || forceEnd > now ? 130 : 0 );
}

// All numbers in these decisions are Raven campaign weapon identifiers.
constexpr int CycleWeaponSP( int current, bool next, bool academy ) {
	if ( academy ) {
		return CycleWeaponJK3( current, next );
	}
	if ( next ) {
		return current < 1 || current >= 13 ? 1 : current + 1;
	}
	return current <= 1 || current > 14 ? 13 : current - 1;
}

constexpr int CycleExplosiveSP( int current ) {
	return current >= 10 && current < 12 ? current + 1 : 10;
}

constexpr int DirectedWeaponNumberSP( int number, bool academy, bool hasSaber, bool hasBaton ) {
	if ( number != 1 || hasSaber ) {
		return number;
	}
	// OpenJK moves Academy's eligibility check after the fallback in
	// CG_Weapon_f. Testing the missing saber first made this unreachable.
	return !academy ? 13 : ( hasBaton ? 17 : 14 );
}

constexpr bool WeaponSelectableSP( int number, bool academy, bool owned, int ammo, int cost, bool riding, bool turbo ) {
	if ( number < 1 || number > ( academy ? 17 : 13 ) ) {
		return false;
	}
	if ( academy && riding && ( turbo || ( number != 1 && number != 3 ) ) ) {
		return false;
	}
	// Both games allow the det pack without checking for a planted charge.
	return owned && ( number == 12 || ammo >= cost );
}
}
