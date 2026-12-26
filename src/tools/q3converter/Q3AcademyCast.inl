// SP_NPC_Jedi uses RANDOM before MASTER before TRAINER. The unflagged
// spawner chooses Jedi or Jedi2 at runtime. Keep that choice on the spawner.
static const char *AcademyCastRole( const entityView_t &entities, const entityString_t &type, int bits, bool library ) {
	if ( entities.Equal( type, "NPC_Jedi" ) ) {
		if ( !library || ( bits & 4 ) ) {
			return "student";
		}
		return ( bits & 2 ) ? "master" : ( bits & 1 ) ? "trainer" : "jedi";
	}

	static const struct castRole_t {
		const char *source;
		const char *role;
	} actors[] = { { "NPC_Alora", "alora" },	 { "NPC_Rebel", "rebel" },		 { "NPC_Luke", "luke" },
				   { "NPC_Rosh_Penin", "rosh" }, { "NPC_Tavion_New", "tavion" }, { "NPC_Player", "jaden" } };

	for ( const castRole_t &actor : actors ) {
		if ( entities.Equal( type, actor.source ) ) {
			return actor.role;
		}
	}
	// Only a scene with its own animation library exports these definitions.
	if ( library ) {
		if ( entities.Equal( type, "NPC_Kyle" ) ) {
			return "kyle";
		}
		if ( entities.Equal( type, "NPC_Kothos" ) ) {
			return "kothos";
		}
		if ( entities.Equal( type, "NPC_Cultist_Saber" ) ) {
			return "cultist";
		}
	}
	return NULL;
}
