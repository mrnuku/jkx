// Copyright (C) 2026 JKX
// Both g_spawn tables bind BSET slots independently. Preserve the authored
// owner even when several slots (or actors) point at the same program.
static bool BindActorBehaviors( assetSet_t &assets, const entityView_t &entities, int index, mapScriptRunner_t &actor,
								const char *scene, uint64_t &work, campaignRunners_t &campaign ) {
	static const struct {
		const char *field;
		const char *role;
		const char *key;
	} slots[] = { { "spawnscript", "spawn", "spawn_function" },
				  { "usescript", "use", "actor_use_function" },
				  { "awakescript", "awake", "awakescript" },
				  { "angerscript", "anger", "anger_function" },
				  { "attackscript", "attack", "attack_function" },
				  { "victoryscript", "victory", "victory_function" },
				  { "lostenemyscript", "lost", "lostenemyscript" },
				  { "painscript", "pain", "actor_pain_function" },
				  { "fleescript", "flee", "fleescript" },
				  { "deathscript", "death", "death_function" },
				  { "delayscript", "delayed", "delayed_function" },
				  { "blockedscript", "blocked", "blocked_function" },
				  { "ffirescript", "ffire", "ffire_function" },
				  { "ffdeathscript", "ffdeath", "ffdeath_function" },
				  { "mindtrickscript", "mindtrick", "mindtrick_function" } };

	if ( actor.actorSpawnDef[ 0 ] ) {
		float count = 0;
		bool  found = false;
		if ( !entities.Scalar( index, "count", count, found ) || !( count >= -1 && count <= 65536 ) ||
			 count != int( count ) ) {
			common->Warning( "ICARUS actor %d has invalid spawn count", index );
			return false;
		}
		if ( found ) {
			actor.actorCount = int( count );
		}
		actor.excludedSkills = ( actor.actorSpawnFlags >> 8 ) & 7;
	}
	campaignRunContext_t context = { assets, work };
	for ( int i = 0; i < int( sizeof( slots ) / sizeof( slots[ 0 ] ) ); ++i ) {
		char callback[ 512 ];
		if ( !RunnerText( entities, index, slots[ i ].field, callback, sizeof( callback ) ) ) {
			common->Warning( "ICARUS actor %d cannot read %s", index, slots[ i ].field );
			return false;
		}
		if ( !callback[ 0 ] || !idStr::Icmp( callback, "null" ) || !idStr::Icmp( callback, "none" ) ||
			 !idStr::Icmp( callback, "default" ) ) {
			continue;
		}
		const char *key = slots[ i ].key;
		if ( !i && actor.actorKind != MAP_ACTOR_NONE && !actor.actorSpawnDef[ 0 ] ) {
			key = "script_init";
		}
		if ( !idStr::Icmpn( callback, "bs_", 3 ) ) {
			if ( !idGameDirPolicy::IsPortableSegment( callback ) ||
				 !actor.AddBehavior( !i ? "behavior" : key, callback ) ) {
				common->Warning( "ICARUS actor %d invalid behavior %s '%s'", index, key, callback );
				return false;
			}
			continue;
		}
		mapScriptRunner_t link = { };
		link.sourceEntity	   = index;
		if ( !CanonicalIcarusPath( callback, link.sourceScript ) ) {
			common->Warning( "ICARUS actor %d invalid %s '%s'", index, slots[ i ].field, callback );
			return false;
		}
		// The retail game precaches each behavior independently. A missing
		// retail program leaves that slot empty. A present but untranslatable
		// program, or an unresolved dependency inside it, still fails the link.
		assetReference_t program;
		if ( outputNamespace.academy && !assets.Find( link.sourceScript, program ) ) {
			common->Warning( "ICARUS actor %d missing source %s '%s'", index, slots[ i ].field, link.sourceScript );
			continue;
		}
		const idStr identity = idStr( slots[ i ].role ) + "/" + link.sourceScript;
		idStr		function = campaign.actorPrograms.GetString( identity );
		if ( function.IsEmpty( ) ) {
			if ( !LinkCampaignRunner( context, campaign, scene, link, slots[ i ].role ) ) {
				common->Warning( "ICARUS actor %d failed to link %s at %d bytes", index, link.sourceScript,
								 campaign.script.Length( ) );
				return false;
			}
			function = va( "%sicarus_%s_%d", outputNamespace.academy ? "jk3::" : "", slots[ i ].role, index );
			campaign.actorPrograms.Set( identity, function );
		}
		if ( !i ) {
			idStr::Copynz( actor.sourceScript, link.sourceScript, sizeof( actor.sourceScript ) );
			if ( actor.actorKind != MAP_ACTOR_NONE && !actor.actorSpawnDef[ 0 ] ) {
				if ( actor.securityKey == 2 ) {
					actor.actorInitialCrouch = false;
				}
			}
		}
		if ( !actor.AddBehavior( key, function.c_str( ) ) ) {
			common->Warning( "ICARUS actor %d rejected %s '%s' (previous '%s')", index, key, function.c_str( ),
							 actor.Behavior( key ) );
			return false;
		}
	}
	return true;
}
