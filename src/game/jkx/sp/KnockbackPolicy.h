// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include <string.h>

namespace jkx {

enum class impulseMode_t {
	NONE,
	DIRECT,
	EXTRA,
	DEATH,
	FLECHETTE
};

// Impact and splash can share a damage declaration. G_RadiusDamage supplies
// its own flags, so a direct rocket waits for death while its blast does not.
inline impulseMode_t ImpulseMode( gameTitle_t title, const char *name, bool radius ) {
	if ( radius ) {
		return !strcmp( name, "noghri_gas_damage" ) ? impulseMode_t::NONE : impulseMode_t::DIRECT;
	}
	if ( !strcmp( name, "flechette_pellet_damage" ) || !strcmp( name, "flechette_npc_pellet_damage" ) ) {
		return impulseMode_t::FLECHETTE;
	}
	if ( title == GAME_JK3 && ( !strcmp( name, "concussion_damage" ) || !strcmp( name, "damage_vehicle_impact" ) ) ) {
		return impulseMode_t::EXTRA;
	}
	if ( !strcmp( name, "academy_heavy_melee_damage" ) || !strcmp( name, "thermal_damage" ) ||
		 !strcmp( name, "flechette_grenade_damage" ) || !strcmp( name, "damage_force_lightning" ) ||
		 !strcmp( name, "damage_target_beam" ) ) {
		return impulseMode_t::DIRECT;
	}
	static const char *const death[] = { "damage_e11_player",
										 "damage_e11_guard",
										 "damage_bryar_player",
										 "damage_bryar_imperial",
										 "disruptor_damage",
										 "demp2_damage",
										 "demp2_pulse_damage",
										 "emplaced_damage",
										 "emplaced_damage_npc",
										 "panel_turret_hit",
										 "map_turret_turbo_hit",
										 "bowcaster_damage",
										 "bowcaster_damage_npc_easy",
										 "bowcaster_damage_npc_normal",
										 "bowcaster_damage_npc_hard",
										 "repeater_primary_damage",
										 "repeater_primary_damage_npc_easy",
										 "repeater_primary_damage_npc_normal",
										 "repeater_primary_damage_npc_hard",
										 "repeater_alt_damage",
										 "repeater_alt_damage_npc_easy",
										 "repeater_alt_damage_npc_normal",
										 "repeater_alt_damage_npc_hard",
										 "rocket_damage",
										 "rocket_damage_npc_easy",
										 "rocket_damage_npc_normal",
										 "rocket_damage_npc_hard",
										 "tusken_damage_npc_easy",
										 "tusken_damage_npc_normal",
										 "tusken_damage_npc_hard",
										 "probe_damage",
										 "probe_damage_hard",
										 "sentry_damage_0",
										 "sentry_damage_1",
										 "sentry_damage_2" };
	for ( const char *def : death ) {
		if ( !strcmp( name, def ) ) {
			return impulseMode_t::DEATH;
		}
	}
	return impulseMode_t::NONE;
}

constexpr impulseMode_t TeamImpulse( gameTitle_t title, impulseMode_t mode, bool sameTeam, bool player ) {
	if ( !sameTeam || mode == impulseMode_t::NONE ) {
		return mode;
	}
	// Academy lets the player knock an ally back only on a lethal hit.
	if ( title == GAME_JK2 || !player ) {
		return impulseMode_t::NONE;
	}
	return mode == impulseMode_t::FLECHETTE ? mode : impulseMode_t::DEATH;
}

constexpr int KnockbackStrength( int damage, impulseMode_t mode ) {
	if ( mode == impulseMode_t::NONE || damage <= 0 ) {
		return 0;
	}
	// G_ApplyKnockback doubles again and caps at 120 after G_Damage.
	// The shotgun-like flechette represents several pellets on the killing shot.
	const int scale = mode == impulseMode_t::FLECHETTE ? 48 : mode == impulseMode_t::EXTRA ? 4 : 2;
	return damage >= ( 120 + scale - 1 ) / scale ? 120 : damage * scale;
}

constexpr int KnockbackTime( int strength ) {
	return strength < 25 ? 50 : strength > 100 ? 200 : strength * 2;
}

constexpr int PlayerKnockdownChance( int skill, bool chase, bool zoom ) {
	return !chase || zoom || skill <= 0 ? 0 : skill == 1 ? 3 : 2;
}

constexpr int KnockdownAnim( bool crouched, float forwardDot, float strength ) {
	return crouched ? 4 : forwardDot > 0.2f ? 3 : strength > 150.0f ? 2 : 1;
}

} // namespace jkx
