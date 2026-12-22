#pragma once

#include "Q3Entities.h"
#include "Q3Infantry.h"

namespace q3converter {

inline constexpr const char *arenaRoles[] = {
	"rancor",		 "wampa",		 "r5d2",		 "r5d2_imp",	  "stormtrooper", "stormtrooper2",
	"stofficer",	 "stofficeralt", "stcommander",	 "rockettrooper", "snowtrooper",  "swamptrooper",
	"swamptrooper2", "tusken",		 "tuskensniper", "boba_fett",	  "noghri",		  "howler" };

struct arenaNPC_t {
	const char *role	  = NULL;
	const char *alternate = NULL;
};

constexpr arenaNPC_t ArenaStormTrooper( int flags, bool officer ) {
	const int effective = officer ? flags | 1 : flags;
	return ( effective & 15 ) ? arenaNPC_t{ StormProfile( effective ) } : arenaNPC_t{ "stormtrooper", "stormtrooper2" };
}

// codemp NPC_spawn.c selects NPC_type before entering the generic spawner.
// Swamp troopers, Tuskens and Noghri preserve an explicit NPC_type.
inline arenaNPC_t ArenaNPCRole( const entityView_t &entities, int i ) {
	const entityString_t *type = entities.Find( i, "classname" );
	if ( !type ) {
		return { };
	}
	if ( entities.Equal( *type, "NPC_Monster_Rancor" ) ) {
		return { "rancor" };
	}
	if ( entities.Equal( *type, "NPC_Monster_Wampa" ) ) {
		return { "wampa" };
	}
	if ( entities.Equal( *type, "NPC_Monster_Howler" ) ) {
		return { "howler" };
	}
	if ( entities.Equal( *type, "NPC_Snowtrooper" ) ) {
		return { "snowtrooper" };
	}
	const bool swamp   = entities.Equal( *type, "NPC_SwampTrooper" );
	const bool tusken  = entities.Equal( *type, "NPC_Tusken" );
	const bool noghri  = entities.Equal( *type, "NPC_Noghri" );
	const bool generic = entities.Equal( *type, "NPC_spawner" );
	if ( generic || swamp || tusken || noghri ) {
		const entityString_t *npc = entities.Find( i, "NPC_type" );
		if ( generic || ( npc && npc->length ) ) {
			for ( const char *role : arenaRoles ) {
				if ( npc && entities.Equal( *npc, role ) ) {
					return { role };
				}
			}
			return { };
		}
		if ( noghri ) {
			return { "noghri" };
		}
	}
	const bool officer = entities.Equal( *type, "NPC_StormtrooperOfficer" );
	const bool droid   = entities.Equal( *type, "NPC_Droid_R5D2" );
	if ( !droid && !swamp && !tusken && !officer && !entities.Equal( *type, "NPC_Stormtrooper" ) ) {
		return { };
	}
	float flags = 0;
	bool  found;
	if ( !entities.Scalar( i, "spawnflags", flags, found ) || flags < 0 || flags > 65535 ) {
		return { };
	}
	const bool first = ( int( flags ) & 1 ) != 0;
	if ( droid ) {
		return { first ? "r5d2_imp" : "r5d2" };
	}
	if ( swamp ) {
		return { first ? "swamptrooper2" : "swamptrooper" };
	}
	if ( tusken ) {
		return { first ? "tuskensniper" : "tusken" };
	}
	return ArenaStormTrooper( int( flags ), officer );
}

} // namespace q3converter
