// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include <string.h>

namespace jkx {

constexpr bool CanKillFromCommand( int now, int respawnTime ) {
	return now - respawnTime >= 5000;
}

// Raven's SP G_NonLocationSpecificDamage exempts direct explosive hits too.
// MOD_CONC is the Academy primary shot. Its alternate beam still has a region:
// Raven's flag gate exempts only hits with BOTH DAMAGE_NO_HIT_LOC and DAMAGE_RADIUS.
inline bool NonLocationSpecificDamage( gameTitle_t title, const char *name ) {
	if ( title == GAME_JK3 && !strcmp( name, "concussion_damage" ) ) {
		return true;
	}
	return !strcmp( name, "repeater_alt_damage" ) || !strcmp( name, "repeater_alt_damage_npc_easy" ) ||
		   !strcmp( name, "repeater_alt_damage_npc_normal" ) || !strcmp( name, "repeater_alt_damage_npc_hard" ) ||
		   !strcmp( name, "rocket_damage" ) || !strcmp( name, "rocket_damage_npc_easy" ) ||
		   !strcmp( name, "rocket_damage_npc_normal" ) || !strcmp( name, "rocket_damage_npc_hard" ) ||
		   !strcmp( name, "flechette_grenade_damage" ) || !strcmp( name, "thermal_damage" ) ||
		   !strcmp( name, "detpack_damage" ) || !strcmp( name, "tripmine_damage" ) ||
		   !strcmp( name, "damage_tripmine" ) || !strcmp( name, "damage_tripmine_player_shot" ) ||
		   !strcmp( name, "academy_melee_damage" ) || !strcmp( name, "academy_heavy_melee_damage" ) ||
		   !strcmp( name, "damage_force_grip" ) || !strcmp( name, "damage_crushing_tree" ) ||
		   !strcmp( name, "damage_tower_crush" );
}

constexpr int RegionDamage( int damage, int quarters ) {
	return damage > 0 ? ( damage * quarters + 3 ) / 4 : damage;
}

constexpr int RageHealthDamageJK3( int health, int damage, bool active, bool noProtection, bool dieOnImpact ) {
	if ( active && health > 0 && damage >= health && !noProtection && !dieOnImpact ) {
		return health - 1;
	}
	return damage;
}

} // namespace jkx
