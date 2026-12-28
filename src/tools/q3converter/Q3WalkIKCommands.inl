// Copyright (C) 2026 JKX
static bool DispatchWalkIKCommand( const idCmdArgs &args ) {
	if ( args.Argc( ) == 4 && !idStr::Icmp( args.Argv( 1 ), "refresh-walk-ik" ) ) {
		const idStr stem = args.Argv( 2 );
		if ( !idGameDirPolicy::IsPortableSegment( stem ) ) {
			return true;
		}
		if ( stem == "kyle_presentation" ) {
			ExportJK2KylePresentation( args.Argv( 3 ), true );
			return true;
		}
		if ( stem == "saber_styles" ) {
			ExportJK2SaberStyles( args.Argv( 3 ), true );
			return true;
		}
		if ( stem == "saber_directions" ) {
			ExportJK2DirectionalSaber( args.Argv( 3 ), true );
			return true;
		}
		for ( const char *actor : jk2Duelists ) {
			if ( stem == actor ) {
				ExportJK2Duelist( args.Argv( 3 ), actor, true, false );
				return true;
			}
		}
		const idStr output = "def/" + stem + ".def";
		void	   *raw	   = NULL;
		if ( fileSystem->ReadFile( output, &raw ) > 0 ) {
			idStr definition( static_cast<const char *>( raw ) );
			fileSystem->FreeFile( raw );
			if ( stem == "cinematic_actors" || stem == "cinematic2_actors" || stem == "cinematic3_actors" ) {
				// Older cast exports lack the role used by NPC_Begin for equipment.
				idStr role = stem;
				role.StripTrailing( "_actors" );
				const idStr model	= "\"model\" \"" + role + "_kyle_model\"";
				const idStr binding = model + "\n\"npc_type\" \"kyle\"";
				if ( definition.Find( model ) < 0 ) {
					common->Warning( "jkxQ3Convert: missing Kyle model in %s", stem.c_str( ) );
					return true;
				}
				if ( definition.Find( binding ) < 0 ) {
					definition.Replace( model, binding );
				}
				if ( ( stem == "cinematic2_actors" && !BindJK2CinematicWalks( args.Argv( 3 ), definition ) ) ||
					 !BindJK2ActorFaces( definition, stem == "cinematic_actors" ? 2 : 3 ) ||
					 !PublishGeneratedFile( output, definition, definition.Length( ) ) ) {
					common->Warning( "jkxQ3Convert: cannot refresh cinematic actor bindings" );
				}
				return true;
			}
			if ( stem == "jk2mp_models" || stem == "jk2mp_team_models" ) {
				definition.Replace( "inherit kyle_saber_style_model\n", "inherit kyle_mp_model\n" );
				definition.Replace(
					"channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n",
					playerChannelsJK2MP );
				PublishGeneratedFile( output, definition, definition.Length( ) );
				return true;
			}
			const bool jan		  = stem == "jan_gameplay_media";
			const bool officer	  = stem == "base_security";
			const bool anatomical = stem == "stormtrooper_af_model";
			const bool guards	  = stem == "shuttle_guards";
			const bool footsteps  = jan || officer || anatomical || guards;
			if ( footsteps ) {
				const char *actor = jan ? "jan" : officer ? "imperial" : "stormtrooper";
				const char *mesh  = officer ? "base_security_officer" : anatomical ? "stormtrooper_af" : actor;
				if ( !BindJK2ActorFootsteps( args.Argv( 3 ), actor, mesh, definition ) ) {
					common->Warning( "jkxQ3Convert: could not refresh footsteps for %s", stem.c_str( ) );
					return true;
				}
			}
			const bool faces = jan || officer || stem == "default_imperial";
			if ( faces && !BindJK2ActorFaces( definition ) ) {
				common->Warning( "jkxQ3Convert: cannot refresh facial bindings for %s", stem.c_str( ) );
				return true;
			}
			if ( !guards && definition.Find( "anim ik_pose " ) < 0 ) {
				PublishWalkIKDefinition( output, definition );
			} else if ( footsteps || faces ) {
				PublishGeneratedFile( output, definition, definition.Length( ) );
			}
		}
		return true;
	}
	return false;
}
