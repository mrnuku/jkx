// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "WeaponIdentity.h"

namespace jkx {
constexpr bool BryarPistol( weapon_t weapon ) {
	return weapon == weapon_t::WP_BRYAR_PISTOL || weapon == weapon_t::WP_BLASTER_PISTOL;
}

// Both arena pistols use WP_BRYAR_PISTOL in flight. The projectile
// declaration carries generic1 to observers without changing the snapshot.
constexpr const char *BryarProjectileMP( int charge ) {
	switch ( charge ) {
		case 2:
			return "bryar_player_projectile_alt_2";
		case 3:
			return "bryar_player_projectile_alt_3";
		case 4:
			return "bryar_player_projectile_alt_4";
		case 5:
			return "bryar_player_projectile_alt_5";
		default:
			return "bryar_player_projectile_alt";
	}
}

// Academy's WP_FireBryarPistol preserves the equipped missile callback
// but reads both damage values from the original Bryar entry.
constexpr weapon_t PistolDamageSourceSP( gameVariant_t variant, weapon_t weapon ) {
	return variant == gameVariant_t::JK3SP && BryarPistol( weapon ) ? weapon_t::WP_BRYAR_PISTOL : weapon;
}

constexpr float BlasterSpread( gameVariant_t variant, bool alternate, bool vehicle, int sight ) {
	if ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) {
		return alternate ? 1.6f : 0.0f;
	}
	if ( variant == gameVariant_t::JK3SP && ( vehicle || sight >= 2 ) ) {
		return 0.0f;
	}
	return alternate ? 1.5f : 0.5f;
}

constexpr float PistolSpreadSP( int aim, bool worker, int sight ) {
	if ( aim >= 5 || sight >= 2 ) {
		return 0.0f;
	}
	return worker ? 0.5f + ( 6 - aim ) * 0.25f : ( 5 - aim ) * 0.25f;
}
} // namespace jkx
