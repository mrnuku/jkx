// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "../sp/NPCInventory.h"

namespace jkx {
struct npcLoadout_t {
	weapon_t equipped;
	int		 weapons;

	constexpr npcLoadout_t( weapon_t primary, weapon_t secondary = weapon_t::WP_NONE )
		: equipped( primary ), weapons( NPCWeaponBit( primary ) | NPCWeaponBit( secondary ) ) {
	}
};

// Q_stricmp for whole names. Only Academy SP also folds the Q_stricmpn
// prefixes. Outcast and Academy MP use case-sensitive Q_strncmp there.
constexpr bool NPCNameMatch( const char *name, const char *token, bool prefix = false, bool fold = true ) {
	while ( *token ) {
		const char c = *name;
		if ( ( fold && c >= 'A' && c <= 'Z' ? c + 'a' - 'A' : c ) != *token ) {
			return false;
		}
		++name;
		++token;
	}
	return prefix || !*name;
}

constexpr bool NPCProfileWeapon( gameVariant_t variant, weapon_t selected ) {
	return ( variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP ) && selected != weapon_t::WP_NONE;
}

// NPC_stats uses WPTable, including Academy MP's alias for its new pistol.
constexpr weapon_t NPCWeaponForName( gameVariant_t variant, const char *name ) {
	using W			 = weapon_t;
	const bool arena = variant == gameVariant_t::JK3MP;
	if ( arena && NPCNameMatch( name, "wp_bryar_old" ) ) {
		return W::WP_BRYAR_PISTOL;
	}
	if ( arena && NPCNameMatch( name, "wp_bryar_pistol" ) ) {
		return W::WP_BLASTER_PISTOL;
	}
	constexpr const char *names[] = {
		"wp_none",		   "wp_saber",		  "wp_bryar_pistol",   "wp_blaster",		 "wp_disruptor", "wp_bowcaster",
		"wp_repeater",	   "wp_demp2",		  "wp_flechette",	   "wp_rocket_launcher", "wp_thermal",	 "wp_trip_mine",
		"wp_det_pack",	   "wp_stun_baton",	  "wp_blaster_pistol", "wp_concussion",		 "wp_melee",	 "wp_jawa",
		"wp_tusken_rifle", "wp_tusken_staff", "wp_scepter",		   "wp_noghri_stick",	 "wp_bot_laser" };
	static_assert( sizeof( names ) / sizeof( names[ 0 ] ) == int( W::WP_BOT_LASER ) + 1 );
	const int last = int( arena ? W::WP_MELEE : W::WP_BOT_LASER );
	for ( int i = 1; i <= last; ++i ) {
		if ( NPCNameMatch( name, names[ i ] ) ) {
			return W( i );
		}
	}
	return W::WP_NONE;
}

// NPC_WeaponsForTeam followed by NPC_SetWeapons. Keep JKX weapon identities
// separate from the three distinct release ordinals.
constexpr npcLoadout_t NPCWeaponsForTeam( gameVariant_t variant, const char *team, int flags, const char *type ) {
	using W			 = weapon_t;
	const bool arena = variant == gameVariant_t::JK3MP;
	const bool fold	 = variant == gameVariant_t::JK3SP;
	if ( !arena && !fold && variant != gameVariant_t::JK2SP ) {
		return W::WP_NONE;
	}
	if ( NPCNameMatch( team, "npcteam_", true ) ) {
		team += 8;
	} else if ( NPCNameMatch( team, "team_", true ) ) {
		team += 5;
	}
	const W pistol = arena ? W::WP_BLASTER : W::WP_BLASTER_PISTOL;
	if ( NPCNameMatch( team, "player" ) ) {
		if ( flags & 2 ) { // SFB_RIFLEMAN precedes SFB_PHASER, even for Jedi.
			return W::WP_REPEATER;
		}
		if ( flags & 4 ) {
			return pistol;
		}
		if ( NPCNameMatch( type, "jedi", true, fold ) || NPCNameMatch( type, "luke" ) ) {
			return W::WP_SABER;
		}
		if ( NPCNameMatch( type, "prisoner", true, fold ) || ( fold && NPCNameMatch( type, "elder", true ) ) ||
			 NPCNameMatch( type, "monmothma" ) ) {
			return W::WP_NONE;
		}
		return NPCNameMatch( type, "bespincop", true, fold ) ? pistol : W::WP_BLASTER;
	}
	if ( !NPCNameMatch( team, "enemy" ) ) {
		return W::WP_NONE;
	}
	if ( NPCNameMatch( type, "tavion" ) || NPCNameMatch( type, "desann" ) ||
		 NPCNameMatch( type, "reborn", true, fold ) || NPCNameMatch( type, "shadowtrooper", true, fold ) ) {
		return W::WP_SABER;
	}
	if ( NPCNameMatch( type, "stofficer", true, fold ) || NPCNameMatch( type, "swamptrooper" ) ) {
		return W::WP_FLECHETTE;
	}
	if ( NPCNameMatch( type, "stcommander" ) || NPCNameMatch( type, "swamptrooper2" ) ||
		 NPCNameMatch( type, "galak_mech" ) || NPCNameMatch( type, "trandoshan" ) ) {
		return W::WP_REPEATER;
	}
	if ( NPCNameMatch( type, "rockettrooper" ) ) {
		return W::WP_ROCKET_LAUNCHER;
	}
	if ( NPCNameMatch( type, "imperial" ) || NPCNameMatch( type, "impworker", true, fold ) ||
		 NPCNameMatch( type, "stormpilot" ) ) {
		return pistol;
	}
	if ( NPCNameMatch( type, "ugnaught", true, fold ) || NPCNameMatch( type, "interrogator" ) ||
		 NPCNameMatch( type, "sentry" ) || NPCNameMatch( type, "protocol", true, fold ) ||
		 NPCNameMatch( type, "atst" ) ) {
		// In SP the two AT-ST weapons belong to the walker mount.
		return W::WP_NONE;
	}
	if ( NPCNameMatch( type, "granshooter" ) ) {
		return W::WP_BLASTER;
	}
	// Academy MP returns a stun baton bit here, but NPC_SetWeapons
	// starts at WP_SABER, after the baton. Explicit profile grants survive.
	const W melee = arena ? W::WP_NONE : W::WP_MELEE;
	if ( NPCNameMatch( type, "granboxer" ) || NPCNameMatch( type, "minemonster" ) || NPCNameMatch( type, "howler" ) ) {
		return melee;
	}
	if ( NPCNameMatch( type, "gran", true, fold ) ) {
		return npcLoadout_t( W::WP_THERMAL, melee );
	}
	if ( NPCNameMatch( type, "rodian" ) ) {
		return W::WP_DISRUPTOR;
	}
	if ( NPCNameMatch( type, "weequay", true, fold ) ) {
		return W::WP_BOWCASTER;
	}
	if ( NPCNameMatch( type, "probe" ) || NPCNameMatch( type, "seeker" ) || NPCNameMatch( type, "remote", fold ) ||
		 NPCNameMatch( type, "mark1" ) || NPCNameMatch( type, "mark2" ) ) {
		return arena ? W::WP_NONE : W::WP_BOT_LASER;
	}
	return W::WP_BLASTER;
}
}
