// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/WeaponIdentity.h"

namespace jkx {
// Academy g_weapon.cpp weaponSpeed, indexed by JKX identity. These are
// aiming coefficients, even when the shot is hitscan or uses a range.
constexpr float MissileSpeedJK3SP( weapon_t weapon, bool alternate ) {
	switch ( weapon ) {
		case weapon_t::WP_BLASTER_PISTOL:
		case weapon_t::WP_BRYAR_PISTOL:
			return 1800.0f;
		case weapon_t::WP_BLASTER:
			return 2300.0f;
		case weapon_t::WP_DISRUPTOR:
			return 16777216.0f;
		case weapon_t::WP_BOWCASTER:
			return 1300.0f;
		case weapon_t::WP_REPEATER:
			return alternate ? 1100.0f : 1600.0f;
		case weapon_t::WP_DEMP2:
			return alternate ? 4096.0f : 1800.0f;
		case weapon_t::WP_FLECHETTE:
			return alternate ? 1000.0f : 3500.0f;
		case weapon_t::WP_ROCKET_LAUNCHER:
			return alternate ? 450.0f : 900.0f;
		case weapon_t::WP_THERMAL:
			return alternate ? 600.0f : 900.0f;
		case weapon_t::WP_CONCUSSION:
			return alternate ? 16777216.0f : 3000.0f;
		case weapon_t::WP_TUSKEN_RIFLE:
			return 3000.0f;
		default:
			return 0.0f;
	}
}

constexpr float BobaLeadSpeed( weapon_t weapon, bool alternate, int health, int maximum, bool flameDone ) {
	if ( !flameDone || health <= 0 || health >= maximum * 0.5f || weapon == weapon_t::WP_DISRUPTOR ||
		 weapon == weapon_t::WP_THERMAL || ( alternate && weapon == weapon_t::WP_ROCKET_LAUNCHER ) ) {
		return 0.0f;
	}
	// None, mines, packs and melee weapons have zero speed already.
	return MissileSpeedJK3SP( weapon, alternate );
}
} // namespace jkx
