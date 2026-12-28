// Copyright (C) 2026 JKX
#pragma once

#include "../jk3sp/weapon/Selection.h"

namespace jkx {
// Raven's cycle debounce gives the skeletal model time to switch. A
// newly selected saber stays up for at least half a second.
constexpr bool SelectionReadySP( int now, int selected, bool saber ) {
	return now - selected >= ( saber ? 500 : 200 );
}

// CG_OutOfAmmoChange tries rockets down through saber, then optional
// explosives and finally the baton. A planted pack permits manual use,
// but neither campaign automatically equips an empty remote.
constexpr int ReplacementNumberSP( int attempt, bool academy, bool safe ) {
	if ( attempt >= 0 && attempt < 9 ) {
		return 9 - attempt;
	}
	if ( !safe && attempt >= 9 && attempt < 12 ) {
		return attempt + 1;
	}
	return attempt == ( safe ? 9 : 12 ) ? ( academy ? 17 : 13 ) : 0;
}

constexpr bool ReplacementAllowedSP( int number, int original, int packs ) {
	return number != original && ( number != 12 || packs > 0 );
}

constexpr int SelectionTimeSP( int now, int inventoryEnd, int forceEnd ) {
	return now + ( inventoryEnd > now || forceEnd > now ? 130 : 0 );
}

// Raven cancels weaponSelectTime on switching strips. Q4 still needs
// weaponSwitchTime for the weapon itself, so mask only its HUD clock.
constexpr int WeaponStripTimeSP( int now, int weaponTime, int itemEnd, int forceEnd ) {
	return ( itemEnd > 0 && itemEnd >= now ) || ( forceEnd > 0 && forceEnd >= now ) ? 0 : weaponTime;
}

// Two-handed Academy mounts add WP_NONE to the rider's cycle. These
// are campaign ordinals, not SDK slots (slot zero is a pistol).
constexpr int CycleRiderWeaponJK3( int current, bool next ) {
	if ( next ) {
		return current == 0 ? 1 : ( current == 1 ? 3 : 0 );
	}
	return current == 0 ? 3 : ( current == 3 ? 1 : 0 );
}

// AnimateRiders holsters the blaster on a boosting speeder only.
// Both mounts put an unlit saber away after the same strict delay.
constexpr bool HolsterRiderWeaponJK3( int weapon, bool animal, bool turbo, bool lit, int elapsed ) {
	return elapsed > 500 && ( ( weapon == 1 && ( !lit || turbo ) ) || ( weapon == 3 && !animal && turbo ) );
}

constexpr int RiderAimSideJK3( int strafe, float enemyRight ) {
	if ( strafe != 0 ) {
		return strafe < 0 ? -1 : 1;
	}
	return enemyRight < -0.5f ? -1 : ( enemyRight > 0.5f ? 1 : 0 );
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
