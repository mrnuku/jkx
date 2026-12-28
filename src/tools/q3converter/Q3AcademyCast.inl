// Copyright (C) 2026 JKX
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

// Resolve the same cinematic definition names in the BSP and model exporters.
// The introductory ensemble owns the shared random student skins. Scenes
// mixing playable companions or teachers with students need their own clips.
static bool DiscoverCastBank( assetSet_t &assets, const idStr &stem, const entityView_t &entities, idStr &rolePrefix,
							  bool &scepter, idDict *roles = NULL ) {
	rolePrefix.Clear( );
	scepter = false;
	// Only campaign export jobs produce a matching model library. Geometry
	// surveys can see a retail bank even when no JKX actor definitions exist.
	const mapEntry_t *entry = FindMap( "jk3/" + stem, "sp", true );
	if ( !entry || stem != entry->options || entry->derived ) {
		return true;
	}
	assetReference_t configuration;
	if ( !assets.Find( "models/players/_humanoid_" + stem + "/animation.cfg", configuration ) ) {
		return true;
	}
	idDict present;
	bool   equipped = false;
	bool   unarmed	= false;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type ||
			 ( !AcademyCastRole( entities, *type, 0, true ) && !entities.Equal( *type, "NPC_Stormtrooper" ) ) ) {
			continue;
		}
		float flags = 0;
		bool  found = false;
		if ( !entities.Scalar( i, "spawnflags", flags, found ) ||
			 ( found && ( flags < 0 || flags > 65535 || flags != float( int( flags ) ) ) ) ) {
			return false;
		}
		const int bits = found ? int( flags ) : 0;
		if ( entities.Equal( *type, "NPC_Stormtrooper" ) ) {
			present.SetBool( "stormtrooper", true );
			continue;
		}
		const char *role = AcademyCastRole( entities, *type, bits, true );
		if ( !( bits & 32 ) ) {
			if ( !idStr::Cmp( role, "rosh" ) ) {
				present.SetBool( "companion", true );
			}
			continue;
		}
		present.SetBool( role, true );
		// SP_NPC_Tavion_New sets tavion_scepter before other variants.
		if ( !idStr::Cmp( role, "tavion" ) ) {
			equipped |= ( bits & 1 ) != 0;
			unarmed |= ( bits & 1 ) == 0;
		}
	}
	scepter = equipped && unarmed;
	present.SetBool( "equipped", equipped );
	const bool ensemble = present.GetBool( "student" ) && !present.GetBool( "companion" ) &&
						  !present.GetBool( "master" ) && !present.GetBool( "trainer" ) && !present.GetBool( "jedi" );
	rolePrefix			= "cin_";
	if ( !ensemble ) {
		rolePrefix += stem + "_";
	}
	if ( roles ) {
		*roles = present;
	}
	return true;
}
