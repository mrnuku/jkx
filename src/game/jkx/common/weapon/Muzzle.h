// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"
#include "../../weapon/WeaponIdentity.h"

namespace jkx {
enum class muzzleTrace_t {
	None,
	AtMuzzleHeight,
	FromOrigin,
	FromEye
};

constexpr muzzleTrace_t MuzzleTrace( gameVariant_t variant, weapon_t weapon, bool alternate ) {
	if ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) {
		if ( weapon == weapon_t::WP_THERMAL ) {
			return muzzleTrace_t::FromEye;
		}
		if ( ( weapon == weapon_t::WP_FLECHETTE && alternate ) ||
			 ( variant == gameVariant_t::JK3MP && weapon == weapon_t::WP_CONCUSSION ) ) {
			return muzzleTrace_t::FromOrigin;
		}
		return muzzleTrace_t::None;
	}
	if ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3SP ) {
		return muzzleTrace_t::None;
	}
	switch ( weapon ) {
		case weapon_t::WP_DISRUPTOR:
			return alternate ? muzzleTrace_t::None : muzzleTrace_t::AtMuzzleHeight;
		case weapon_t::WP_BRYAR_PISTOL:
		case weapon_t::WP_BLASTER_PISTOL:
		case weapon_t::WP_BLASTER:
		case weapon_t::WP_BOWCASTER:
		case weapon_t::WP_REPEATER:
		case weapon_t::WP_DEMP2:
		case weapon_t::WP_FLECHETTE:
		case weapon_t::WP_ROCKET_LAUNCHER:
		case weapon_t::WP_THERMAL:
		case weapon_t::WP_TRIP_MINE:
		case weapon_t::WP_DET_PACK:
		case weapon_t::WP_STUN_BATON:
			return muzzleTrace_t::AtMuzzleHeight;
		case weapon_t::WP_JAWA:
		case weapon_t::WP_SCEPTER:
		case weapon_t::WP_CONCUSSION:
		case weapon_t::WP_TUSKEN_RIFLE:
		case weapon_t::WP_NOGHRI_STICK:
			return variant == gameVariant_t::JK3SP ? muzzleTrace_t::AtMuzzleHeight : muzzleTrace_t::None;
		default:
			return muzzleTrace_t::None;
	}
}

constexpr float MuzzleRadius( muzzleTrace_t trace ) {
	return trace == muzzleTrace_t::AtMuzzleHeight ? 5.0f : trace == muzzleTrace_t::FromEye ? 3.0f : 0.0f;
}
} // namespace jkx
