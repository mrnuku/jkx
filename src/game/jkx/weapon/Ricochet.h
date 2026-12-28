// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "../common/weapon/MissileBounce.h"
#include "WeaponIdentity.h"

namespace jkx {
enum class ricochet_t {
	SILENT,
	THERMAL,
	FLECHETTE,
	BOWCASTER,
	BOWCASTER_WALL,
	BLASTER
};

constexpr ricochet_t Ricochet( gameVariant_t variant, weapon_t weapon, bool world, bool saber, bool shield = false ) {
	if ( variant == gameVariant_t::JK3MP && shield ) {
		// The fallback event also selects blaster deflection (eventParm zero).
		return weapon == weapon_t::WP_BOWCASTER ? ricochet_t::BOWCASTER : ricochet_t::BLASTER;
	}
	if ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) {
		// EV_SABER_BLOCK with eventParm zero. EV_GRENADE_BOUNCE itself
		// has no client action. G_BounceMissile supplies thermal audio.
		if ( saber ) {
			return ricochet_t::BLASTER;
		}
		return weapon == weapon_t::WP_THERMAL ? ricochet_t::THERMAL : ricochet_t::SILENT;
	}
	if ( weapon == weapon_t::WP_BOWCASTER ) {
		return variant == gameVariant_t::JK3SP && world && !saber ? ricochet_t::BOWCASTER_WALL : ricochet_t::BOWCASTER;
	}
	if ( saber || weapon == weapon_t::WP_BLASTER || weapon == weapon_t::WP_BRYAR_PISTOL ||
		 ( variant == gameVariant_t::JK3SP && weapon == weapon_t::WP_BLASTER_PISTOL ) ) {
		return ricochet_t::BLASTER;
	}
	// CG_BounceEffect uses the grenade pair for all remaining weapons except flechettes.
	return weapon == weapon_t::WP_FLECHETTE ? ricochet_t::FLECHETTE : ricochet_t::THERMAL;
}

constexpr bool ThermalBounceSoundMP( float normalZ, float reboundSpeed ) {
	return !MissileStops( false, false, true, normalZ, 0.0f, reboundSpeed * reboundSpeed );
}
}
