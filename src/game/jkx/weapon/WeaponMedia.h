// Copyright (C) 2026 JKX
#pragma once

#include "Bryar.h"

namespace jkx {
// Cache the same sprite selected at the muzzle, including both Academy pistols.
constexpr const char *ChargeMaterial( weapon_t weapon ) {
	if ( BryarPistol( weapon ) ) {
		return "jkx/charge/bryar";
	}
	switch ( weapon ) {
		case weapon_t::WP_DEMP2:
			return "jkx/charge/demp2";
		case weapon_t::WP_BOWCASTER:
			return "jkx/charge/bowcaster";
		default:
			return nullptr;
	}
}

// CG_RegisterItemVisuals registers the weapon even for an ammo box if
// the ammo itself equips a thermal, trip mine or detonation pack.
constexpr bool PickupWeaponMediaSP( weapon_t weapon, bool ammoOnly, bool academy ) {
	if ( ammoOnly ) {
		return weapon == weapon_t::WP_THERMAL || weapon == weapon_t::WP_TRIP_MINE || weapon == weapon_t::WP_DET_PACK;
	}
	return weapon != weapon_t::WP_NONE && ( academy || weapon != weapon_t::WP_CONCUSSION );
}
}
