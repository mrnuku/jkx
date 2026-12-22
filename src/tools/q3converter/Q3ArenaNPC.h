#pragma once

#include "Q3Entities.h"

namespace q3converter {

// The stock Siege non-vehicle spawners set NPC_type before entering the
// generic spawner. Restrict explicit NPC_spawner to these supported rigs.
inline const char *ArenaNPCRole( const entityView_t &entities, int i ) {
	const entityString_t *type = entities.Find( i, "classname" );
	if ( !type ) {
		return NULL;
	}
	if ( entities.Equal( *type, "NPC_Monster_Rancor" ) ) {
		return "rancor";
	}
	if ( entities.Equal( *type, "NPC_Monster_Wampa" ) ) {
		return "wampa";
	}
	if ( entities.Equal( *type, "NPC_Droid_R5D2" ) ) {
		float flags = 0;
		bool  found;
		if ( !entities.Scalar( i, "spawnflags", flags, found ) || flags < 0 || flags > 65535 ) {
			return NULL;
		}
		return int( flags ) & 1 ? "r5d2_imp" : "r5d2";
	}
	if ( entities.Equal( *type, "NPC_spawner" ) ) {
		const entityString_t *npc	  = entities.Find( i, "NPC_type" );
		const char *const	  roles[] = { "rancor", "wampa", "r5d2", "r5d2_imp" };
		for ( const char *role : roles ) {
			if ( npc && entities.Equal( *npc, role ) ) {
				return role;
			}
		}
	}
	return NULL;
}

} // namespace q3converter
