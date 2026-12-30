// Copyright (C) 2026 JKX
// SP_NPC_Gran, SP_NPC_Prisoner and SP_NPC_Stormtrooper select the
// second profile on draw zero. SP_NPC_Weequay enumerates in order.
static const struct academyAppearanceGroup_t {
	const char *group;
	const char *members[ 4 ];
} academyAppearanceGroups[] = { { "gran_pair", { "gran2", "gran" } },
								{ "elder_pair", { "elder2", "elder" } },
								{ "weequay_group", { "weequay", "weequay2", "weequay3", "weequay4" } },
								{ "storm_pair", { "stormtrooper2", "stormtrooper" } } };

// SP_NPC_Ragnos sets the NPC type unconditionally. SP_NPC_spawner reads
// NPC_type instead. Both retain their own animation.cfg in a humanoid scene.
static const struct castRig_t {
	const char *classname;
	const char *role;
	const char *idle;
} castRigs[] = { { "NPC_Ragnos", "ragnos", "ROOT" }, { "NPC_spawner", "rocks", NULL } };

static const char *AcademyCastRig( const entityView_t &entities, const entityString_t &type, int index ) {
	const bool			  generic = entities.Equal( type, "NPC_spawner" );
	const entityString_t *profile = generic && index >= 0 ? entities.LastField( index, "NPC_type" ) : NULL;
	for ( const castRig_t &rig : castRigs ) {
		if ( entities.Equal( type, rig.classname ) &&
			 ( !generic || ( profile && entities.Equal( *profile, rig.role ) ) ) ) {
			return rig.role;
		}
	}
	return NULL;
}

// SP_NPC_Jedi uses RANDOM before MASTER before TRAINER. The unflagged
// spawner chooses Jedi or Jedi2 at runtime. Keep that choice on the spawner.
static const char *AcademyCastRole( const entityView_t &entities, const entityString_t &type, int bits, bool library,
									int index = -1 ) {
	if ( entities.Equal( type, "NPC_Jedi" ) ) {
		if ( !library || ( bits & 4 ) ) {
			return "student";
		}
		return ( bits & 2 ) ? "master" : ( bits & 1 ) ? "trainer" : "jedi";
	}

	if ( library && ( bits & 1 ) ) {
		if ( entities.Equal( type, "NPC_Rosh_Penin" ) ) {
			return "rosh_dark";
		}
		if ( entities.Equal( type, "NPC_Alora" ) ) {
			return "alora_dual";
		}
		if ( entities.Equal( type, "NPC_Kothos" ) ) {
			return "vkothos";
		}
	}
	if ( library && ( bits & 3 ) == 2 && entities.Equal( type, "NPC_Tavion_New" ) ) {
		return "tavion_sith_sword";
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
		if ( const char *rig = AcademyCastRig( entities, type, index ) ) {
			return rig;
		}
		if ( entities.Equal( type, "NPC_Kyle" ) ) {
			return "kyle";
		}
		if ( entities.Equal( type, "NPC_Kothos" ) ) {
			return "kothos";
		}
		if ( entities.Equal( type, "NPC_Cultist_Saber" ) ) {
			return "cultist";
		}
		// Scripted doubles use the same class, flags and explicit skin
		// choices as their gameplay counterparts.
		if ( index >= 0 && ( entities.Equal( type, "NPC_Jawa" ) || entities.Equal( type, "NPC_Prisoner" ) ||
							 entities.Equal( type, "NPC_Cultist" ) ) ) {
			const arenaNPC_t specialist = AcademySpecialist( entities, index, type, false );
			return specialist.randomSaber ? NULL : specialist.role;
		}
		for ( const academyInfantry_t &spawner : academyInfantry ) {
			if ( !entities.Equal( type, spawner.classname ) ) {
				continue;
			}
			char				  authored[ 128 ] = { };
			const entityString_t *name			  = index < 0 ? NULL : entities.LastField( index, "NPC_type" );
			if ( name && !entities.CopyString( *name, authored, sizeof( authored ) ) ) {
				return NULL;
			}
			const char *profile = AcademyInfantryProfile( spawner, bits, authored,
														  index >= 0 && entities.Find( index, "message" ) != NULL );
			return profile;
		}
	}
	return NULL;
}

// The shared bank owns the unqualified cin_ names used by the player and
// student declarations. Other banks always have their own namespace, even
// when two scenes have the exact same cast.
static const char sharedCastStem[] = "yavin1";

static bool DiscoverCastBank( assetSet_t &assets, const idStr &stem, const entityView_t &entities, idStr &rolePrefix,
							  bool &scepter, bool &playerOnly, idDict *roles = NULL ) {
	rolePrefix.Clear( );
	scepter = false;
	playerOnly				= false;
	assetReference_t configuration;
	if ( !assets.Find( "models/players/_humanoid_" + stem + "/animation.cfg", configuration ) ||
		 !assets.Find( "models/players/_humanoid_" + stem + "/_humanoid_" + stem + ".gla", configuration ) ) {
		return true;
	}
	idDict present;
	bool   equipped = false;
	bool   unarmed	= false;
	bool   humanoid = false;
	bool   other	= false;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.LastField( i, "classname" );
		if ( !type || type->length < 4 || idStr::Icmpn( entities.StringData( *type ), "NPC_", 4 ) ) {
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
			present.SetBool( "trooperSkin", true );
		}
		const char *role = AcademyCastRole( entities, *type, bits, true, i );
		if ( !role ) {
			continue;
		}
		// SP_NPC_Player always creates a double. CINEMATIC changes behavior,
		// not whether ICARUS can address that actor or request a pose.
		if ( !( bits & 32 ) && idStr::Cmp( role, "jaden" ) ) {
			if ( !idStr::Cmp( role, "rosh" ) ) {
				present.SetBool( "companion", true );
			}
			continue;
		}
		present.SetBool( role, true );
		humanoid = true;
		other |= idStr::Cmp( role, "jaden" ) != 0;
		for ( const academyAppearanceGroup_t &choice : academyAppearanceGroups ) {
			if ( idStr::Cmp( role, choice.group ) ) {
				continue;
			}
			for ( const char *member : choice.members ) {
				if ( member ) {
					present.SetBool( member, true );
				}
			}
		}
		// SP_NPC_Tavion_New sets tavion_scepter before other variants.
		if ( !idStr::Cmp( role, "tavion" ) ) {
			equipped |= ( bits & 1 ) != 0;
			unarmed |= ( bits & 1 ) == 0;
		}
	}
	if ( !humanoid ) {
		return true;
	}
	playerOnly = !other;
	scepter = equipped && unarmed;
	present.SetBool( "equipped", equipped );
	rolePrefix			= "cin_";
	if ( stem.Icmp( sharedCastStem ) ) {
		rolePrefix += stem + "_";
	}
	if ( roles ) {
		*roles = present;
	}
	return true;
}
