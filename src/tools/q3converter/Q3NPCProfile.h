// Copyright (C) 2026 JKX
#pragma once
#include "Q3Infantry.h"

namespace q3converter {

// SP_NPC_Stormtrooper always replaces NPC_type. Other specialist
// spawners keep an explicit profile before considering their own flags.
struct academyInfantry_t {
	const char *classname;
	const char *ordinary;
	const char *first;
	const char *second;
	const char *fourth;
	bool		authored;
};

static const academyInfantry_t academyInfantry[] = {
	{ "NPC_Stormtrooper", "storm_pair", "stofficer", "stcommander", "stofficeralt", false },
	{ "NPC_StormtrooperOfficer", "storm_pair", "stofficer", "stcommander", "stofficeralt", false },
	{ "NPC_Snowtrooper", "snowtrooper", NULL, NULL, NULL, false },
	{ "NPC_Tie_Pilot", "stormpilot", NULL, NULL, NULL, false },
	{ "NPC_ImpWorker", "impworker", NULL, NULL, NULL, false },
	{ "NPC_RocketTrooper", "rockettrooper2", "rockettrooper2officer", NULL, NULL, true },
	{ "NPC_HazardTrooper", "hazardtrooper", "hazardtrooperofficer", "hazardtrooperconcussion", NULL, true },
	{ "NPC_SwampTrooper", "swamptrooper", "swamptrooper2", NULL, NULL, true },
	{ "NPC_Imperial", "imperial", "impofficer", "impcommander", NULL, true },
	{ "NPC_Tusken", "tusken", "tuskensniper", NULL, NULL, true },
	{ "NPC_Noghri", "noghri", NULL, NULL, NULL, true },
	{ "NPC_Human_Merc", "human_merc", "human_merc_bow", "human_merc_rep", "human_merc_flc", true },
	{ "NPC_Gran", "gran_pair", "granshooter", "granboxer", NULL, true },
	{ "NPC_Rodian", "rodian", "rodian2", NULL, NULL, true },
	{ "NPC_Weequay", "weequay_group", NULL, NULL, NULL, true },
	{ "NPC_Trandoshan", "trandoshan", NULL, NULL, NULL, true },
	{ "NPC_BobaFett", "boba_fett", NULL, NULL, NULL, false },
	{ "NPC_Chewbacca", "chewie", NULL, NULL, NULL, false },
	{ "NPC_Bartender", "bartender", NULL, NULL, NULL, false },
	{ "NPC_Merchant", "merchant", NULL, NULL, NULL, false },
	{ "NPC_Rax", "rax", NULL, NULL, NULL, false },
	{ "NPC_Lannik_Racto", "lannik_racto", NULL, NULL, NULL, false },
	{ "NPC_Saboteur", "saboteur", "saboteursniper", "saboteurpistol", "saboteurcommando", true } };

// NPC_spawner and explicit overrides take a real profile, never one of
// the generated groups that roll a profile when the spawner first loads.
inline const char *NamedAcademyInfantry( const char *authored ) {
	for ( const academyInfantry_t &entry : academyInfantry ) {
		const char *names[] = { entry.ordinary, entry.first, entry.second, entry.fourth };
		for ( const char *name : names ) {
			if ( name && idStr::Cmp( name, "storm_pair" ) && idStr::Cmp( name, "gran_pair" ) &&
				 idStr::Cmp( name, "weequay_group" ) && !idStr::Icmp( name, authored ) ) {
				return name;
			}
		}
	}
	const char *extras[] = { "stormtrooper",   "stormtrooper2", "rockettrooper", "human_merc_key",
							 "human_merc_cnc", "gran",			"gran2",		 "weequay",
							 "weequay2",	   "weequay3",		"weequay4" };
	for ( const char *name : extras ) {
		if ( !idStr::Icmp( name, authored ) ) {
			return name;
		}
	}
	return NULL;
}

inline const char *AcademyInfantryProfile( const academyInfantry_t &spawner, int flags, const char *authored,
										   bool hasMessage = false ) {
	if ( !idStr::Cmp( spawner.ordinary, "storm_pair" ) ) {
		return StormProfile( flags );
	}
	if ( spawner.authored && *authored ) {
		return NamedAcademyInfantry( authored );
	}
	// SP_NPC_Human_Merc checks the key before any weapon flag, but only
	// when the mapper has not supplied an explicit NPC_type.
	if ( !idStr::Cmp( spawner.ordinary, "human_merc" ) ) {
		if ( hasMessage ) {
			return "human_merc_key";
		}
		if ( ( flags & 15 ) == 8 ) {
			return "human_merc_cnc";
		}
	}
	return ( flags & 1 ) && spawner.first	 ? spawner.first
		   : ( flags & 2 ) && spawner.second ? spawner.second
		   : ( flags & 4 ) && spawner.fourth ? spawner.fourth
											 : spawner.ordinary;
}

inline const char *OutcastInfantryProfile( bool swamp, int flags, const char *authored ) {
	if ( !swamp ) {
		return StormProfile( flags );
	}
	if ( !*authored ) {
		return flags & 1 ? "swamptrooper2" : "swamptrooper";
	}
	for ( const char *profile : outcastInfantry ) {
		if ( !idStr::Icmp( profile, authored ) ) {
			return profile;
		}
	}
	return NULL;
}

// Both NPC_stats parsers translate unknown ranks to civilian.
inline int NPCRank( const char *rank ) {
	const char *const names[] = { "civilian", "crewman", "ensign", "ltjg", "lt", "ltcomm", "commander", "captain" };
	for ( int i = 0; i < 8; ++i ) {
		if ( !idStr::Icmp( rank, names[ i ] ) ) {
			return i;
		}
	}
	return 0;
}

// NPC_ParseParms rejects an out-of-range override without losing an earlier
// valid entry. A zero sight range or gait speed is intentional.
inline bool NPCStatValid( const char *key, const idStr &value ) {
	const char *const ratings[] = { "aggression", "aim", "evasion", "intelligence", "move", "reactions" };
	for ( const char *rating : ratings ) {
		if ( !idStr::Icmp( key, rating ) ) {
			return value.IsNumeric( ) && atoi( value ) >= 1 && atoi( value ) <= 5;
		}
	}
	if ( !idStr::Icmp( key, "hfov" ) || !idStr::Icmp( key, "vfov" ) ) {
		const int scale = !idStr::Icmp( key, "vfov" ) ? 2 : 1;
		return value.IsNumeric( ) && atoi( value ) >= scale && atoi( value ) <= 180 * scale;
	}
	if ( !idStr::Icmp( key, "yawSpeed" ) ) {
		return value.IsNumeric( ) && atoi( value ) > 0;
	}
	const char *const ranges[] = { "earshot",	"visrange", "vigilance",   "shootDistance",
								   "walkSpeed", "runSpeed", "acceleration" };
	for ( const char *range : ranges ) {
		if ( !idStr::Icmp( key, range ) ) {
			return value.IsNumeric( ) && atof( value ) >= 0.0;
		}
	}
	return true;
}

// Academy Q3_Interface.cpp and codemp bg_saga.c WPTable. Each valid weapon grants ownership.
// Only the last one determines whether NPC_Begin should fall back to the team.
inline const char *NPCWeaponName( const char *value, bool arena ) {
	if ( !idStr::Icmp( value, "null" ) ) {
		return "wp_none";
	}
	const char *const shared[] = { "wp_none",		  "wp_saber",			"wp_blaster_pistol", "wp_blaster",
								   "wp_disruptor",	  "wp_bowcaster",		"wp_repeater",		 "wp_demp2",
								   "wp_flechette",	  "wp_rocket_launcher", "wp_thermal",		 "wp_trip_mine",
								   "wp_det_pack",	  "wp_concussion",		"wp_melee",			 "wp_stun_baton",
								   "wp_bryar_pistol", "wp_emplaced_gun",	"wp_turret" };
	for ( const char *weapon : shared ) {
		if ( !idStr::Icmp( weapon, value ) ) {
			return weapon;
		}
	}
	// A Tusken's campaign weapon is unknown to MP. NPC_ParseParms ignores
	// it without displacing an earlier valid weapon or suppressing NPC_SetWeapons.
	if ( arena ) {
		return !idStr::Icmp( value, "wp_bryar_old" ) ? "wp_bryar_old" : NULL;
	}
	const char *const campaign[] = { "wp_bot_laser",	   "wp_atst_main",	 "wp_atst_side",	"wp_tie_fighter",
									 "wp_rapid_fire_conc", "wp_jawa",		 "wp_tusken_rifle", "wp_tusken_staff",
									 "wp_scepter",		   "wp_noghri_stick" };
	for ( const char *weapon : campaign ) {
		if ( !idStr::Icmp( weapon, value ) ) {
			return weapon;
		}
	}
	return NULL;
}

inline void NPCWeaponField( idDict &profile, const char *value, bool arena = false ) {
	const char *weapon = NPCWeaponName( value, arena );
	if ( weapon ) {
		profile.Set( "weapon", weapon );
		const idStr owns = va( "owns_%s", weapon + 3 );
		if ( !profile.GetBool( owns ) ) {
			idStr list = profile.GetString( "npc_weapons_list" );
			if ( list.Length( ) ) {
				list += " ";
			}
			list += weapon;
			profile.Set( "npc_weapons_list", list );
			profile.SetBool( owns, true );
		}
	}
}

// NPC_ParseParms applies non-default percentages in source order. Keep
// this separate from hull dimensions and from already scaled skeletal jobs.
inline void NPCScaleFieldSP( idVec3 &axes, const idStr &name, const idStr &value ) {
	const bool uniform = !name.Icmp( "scale" );
	const int  axis	   = !name.Icmp( "scaleX" ) ? 0 : !name.Icmp( "scaleY" ) ? 1 : !name.Icmp( "scaleZ" ) ? 2 : -1;
	if ( ( !uniform && axis < 0 ) || !value.IsNumeric( ) ) {
		return;
	}
	const int percent = atoi( value );
	if ( percent < 0 || percent == 100 ) {
		return;
	}
	const float factor = percent / 100.0f;
	if ( uniform ) {
		axes.Set( factor, factor, factor );
	} else {
		axes[ axis ] = factor;
	}
}

inline void AppendNPCScaleSP( const idVec3 &scale, idStr &out ) {
	if ( scale.LengthSqr( ) > 0.0f ) {
		out += va( "\"modelScale\" \"%g %g %g\"\n", scale.x, scale.y, scale.z );
	}
}

inline void NPCProfileFields( const idDict &profile, idStr &out, bool academy = true, bool multiplayer = false ) {
	const char *rank  = profile.GetString( "rank", "civilian" );
	const int	index = NPCRank( rank );
	out += va( "\"npc_rank\" \"%s\"\n\"rank\" \"%d\"\n", index ? rank : "civilian", index );
	const char *const fields[][ 2 ] = { { "fullName", "fullName" },
										{ "playerTeam", "npc_team" },
										{ "enemyTeam", "npc_enemy_team" },
										{ "weapon", "npc_weapon" },
										{ "npc_weapons_list", "npc_weapons_list" },
										{ "moveType", "npc_move_type" } };
	for ( const char *const( &field )[ 2 ] : fields ) {
		// Academy campaign NPC_ParseParms explicitly ignores fullName.
		if ( academy && !multiplayer && !idStr::Icmp( field[ 0 ], "fullName" ) ) {
			continue;
		}
		// Only Academy parses repeated weapon entries from the NPC definition.
		if ( !academy && ( !idStr::Icmp( field[ 0 ], "weapon" ) || !idStr::Icmp( field[ 0 ], "npc_weapons_list" ) ) ) {
			continue;
		}
		const char *value = profile.GetString( field[ 0 ] );
		if ( *value && !strpbrk( value, "\"\\\n\r" ) ) {
			out += va( "\"%s\" \"%s\"\n", field[ 1 ], value );
		}
	}
	const char *const ratings[] = { "aggression", "aim", "evasion", "intelligence", "move", "reactions" };
	for ( const char *rating : ratings ) {
		out += va( "\"%s\" \"%d\"\n", rating, profile.GetInt( rating, "3" ) );
	}
	out +=
		va( "\"hfov\" \"%d\"\n\"vfov\" \"%d\"\n", profile.GetInt( "hfov", "90" ), profile.GetInt( "vfov", "120" ) / 2 );
	out +=
		va( "\"vis_range\" \"%g\"\n\"earshot\" \"%g\"\n\"vigilance\" \"%g\"\n", profile.GetFloat( "visrange", "1024" ),
			profile.GetFloat( "earshot", "1024" ), profile.GetFloat( "vigilance", "0.1" ) );
	out += va( "\"walk_speed\" \"%d\"\n\"run_speed\" \"%d\"\n\"npc_acceleration\" \"%d\"\n",
			   profile.GetInt( "walkSpeed", "90" ), profile.GetInt( "runSpeed", "300" ),
			   profile.GetInt( "acceleration", "15" ) );
	const float range = profile.GetFloat( "shootDistance" );
	if ( range > 0 ) {
		out += va( "\"shootDistance\" \"%g\"\n", range );
	}
}

} // namespace q3converter
