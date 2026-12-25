static bool DispatchEquipmentCommand( const idCmdArgs &args ) {
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-hall-explosions" ) == 0 ) {
		ExportJK2PostHallExplosions( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) >= 2 && idStr::Icmp( args.Argv( 1 ), "grid-sample" ) == 0 ) {
		if ( args.Argc( ) != 8 && ( args.Argc( ) != 9 || idStr::Icmp( args.Argv( 8 ), "neighbors" ) != 0 ) ) {
			common->Printf( "jkxQ3Convert grid-sample <x> <y> <z> <nx> <ny> <nz> [neighbors]\n" );
			return true;
		}
		idCmdArgs command;
		command.AppendArg( "rendererLightGridSample" );
		for ( int index = 2; index < args.Argc( ); ++index ) {
			command.AppendArg( args.Argv( index ) );
		}
		cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, command );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-fuel-smoke" ) == 0 ) {
		ExportJK2PostFuelSmoke( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 4 && !idStr::Icmp( args.Argv( 1 ), "jk2-player-thermal" ) &&
		 !idStr::Icmp( args.Argv( 3 ), "--definition-only" ) ) {
		assetSet_t assets;
		if ( !OpenSources( args.Argv( 2 ), assets ) || !PublishThermalDefinition( assets ) ) {
			common->Warning( "jkxQ3Convert: thermal definition refresh failed" );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-thermal" ) == 0 ) {
		ExportJK2PlayerThermal( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-demp2" ) == 0 ) {
		ExportJK2PlayerDEMP2( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-rocket-view" ) == 0 ) {
		ExportTaggedWeaponView( args.Argv( 2 ), JK2_VIEW_ROCKET );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-rocket" ) == 0 ) {
		ExportJK2PlayerRocket( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-flechette-view" ) == 0 ) {
		ExportTaggedWeaponView( args.Argv( 2 ), JK2_VIEW_FLECHETTE );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-flechette" ) == 0 ) {
		ExportJK2PlayerFlechette( args.Argv( 2 ) );
		return true;
	}
	// Refresh declarations independently of already installed meshes and samples.
	if ( args.Argc( ) == 2 && !idStr::Icmp( args.Argv( 1 ), "jk2-deployable-definitions" ) ) {
		for ( int i = 0; i < 2; ++i ) {
			const idStr output		 = va( "generated/def/player_%s.def", i ? "detpack" : "tripmine" );
			const idStr declarations = PlayerDeployableDecl( i != 0 );
			if ( !PublishGeneratedFile( output, declarations.c_str( ), declarations.Length( ) ) ) {
				common->Warning( "jkxQ3Convert: could not export %s", output.c_str( ) );
				return true;
			}
		}
		common->Printf( "jkxQ3Convert: exported deployable definitions\n" );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-tripmine" ) == 0 ) {
		ExportJK2PlayerDeployable( args.Argv( 2 ), false );
		return true;
	}
	if ( !outputNamespace.academy && args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "jk2-hud-holdables" ) ) {
		if ( !ExportOutcastHoldables( args.Argv( 2 ) ) ) {
			common->Warning( "jkxQ3Convert: Outcast holdable export failed" );
		} else {
			common->Printf( "jkxQ3Convert: Outcast holdable export complete\n" );
		}
		return true;
	}
	if ( !outputNamespace.academy && !idStr::Icmp( args.Argv( 1 ), "jk2-arsenal-data" ) &&
		 ( args.Argc( ) == 3 || ( args.Argc( ) == 4 && !idStr::Cmp( args.Argv( 3 ), "--batch" ) ) ) ) {
		assetSet_t	assets;
		idStr		output;
		const idStr path = "def/jk2_arsenal_data.def";
		if ( !OpenSources( args.Argv( 2 ), assets ) ||
			 !( args.Argc( ) == 4 ? ExportArsenalBatch( assets, false )
								  : RefreshFileSlotAvailable( path ) && BuildArsenalData( assets, false, output ) &&
										PublishGeneratedFile( path, output.c_str( ), output.Length( ) ) ) ) {
			common->Warning( "jkxQ3Convert: Outcast arsenal export failed" );
		} else {
			common->Printf( "jkxQ3Convert: Outcast arsenal export complete\n" );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-arsenal-pickups" ) == 0 ) {
		ExportJK2ArsenalPickups( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-detpack" ) == 0 ) {
		ExportJK2PlayerDeployable( args.Argv( 2 ), true );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-disruptor-view" ) == 0 ) {
		ExportTaggedWeaponView( args.Argv( 2 ), JK2_VIEW_DISRUPTOR );
		return true;
	}
	// Refresh the two impact declarations in an existing conversion
	// without re-exporting any meshes or replacing other weapon media.
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "impact-media" ) ) {
		assetSet_t assets;
		if ( !OpenSources( args.Argv( 2 ), assets ) || !PublishDisruptorDefinition( assets ) ||
			 !PublishRepeaterBlast( "effects/jk3/concussion_explosion.fx", true ) ) {
			common->Warning( "jkxQ3Convert: impact media refresh failed" );
			return true;
		}
		common->Printf( "jkxQ3Convert: refreshed disruptor and concussion impacts\n" );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-disruptor" ) == 0 ) {
		ExportJK2PlayerDisruptor( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-bowcaster" ) == 0 ) {
		ExportJK2PlayerBowcaster( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-repeater-view" ) == 0 ) {
		ExportTaggedWeaponView( args.Argv( 2 ), JK2_VIEW_REPEATER );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-repeater" ) == 0 ) {
		ExportJK2PlayerRepeater( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-baton-view" ) == 0 ) {
		ExportTaggedWeaponView( args.Argv( 2 ), JK2_VIEW_BATON );
		return true;
	}
	if ( args.Argc( ) == 3 || ( args.Argc( ) == 4 && ( idStr::Icmp( args.Argv( 3 ), "--definition-only" ) == 0 ||
													   idStr::Icmp( args.Argv( 3 ), "--mesh-only" ) == 0 ) ) ) {
		for ( const char *actor : jk2Duelists ) {
			if ( idStr::Icmp( args.Argv( 1 ), va( "jk2-%s", actor ) ) == 0 ) {
				ExportJK2Duelist( args.Argv( 2 ), actor,
								  args.Argc( ) == 4 && !idStr::Icmp( args.Argv( 3 ), "--definition-only" ),
								  args.Argc( ) == 4 && !idStr::Icmp( args.Argv( 3 ), "--mesh-only" ) );
				return true;
			}
		}
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-baton" ) == 0 ) {
		ExportJK2PlayerBaton( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-e11" ) == 0 ) {
		ExportJK2PlayerE11( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-e11-effects" ) == 0 ) {
		ExportJK2E11Effects( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-turret-effects" ) == 0 ) {
		ExportJK2TurretEffects( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "outcast-gameplay-sounds" ) ) {
		if ( outputNamespace.academy || idStr::Cmp( outputNamespace.assets, "jk2" ) ) {
			common->Warning( "jkxQ3Convert: outcast-gameplay-sounds requires Outcast assets" );
			return true;
		}
		ExportOutcastGameplaySounds( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "outcast-saber-sounds" ) ) {
		ExportOutcastSaberSounds( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "saber-bounce" ) ) {
		assetSet_t assets;
		if ( OpenSources( args.Argv( 2 ), assets ) ) {
			ExportSaberBounce( assets );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-saber-contacts" ) == 0 ) {
		ExportJK2SaberContacts( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "jk2-jedi-hilts" ) ) {
		ExportJK2JediHilts( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Cmp( args.Argv( 1 ), "jk2-force-puff" ) ) {
		assetSet_t		 assets;
		assetReference_t ref;
		idList<byte>	 bytes;
		const idStr		 output = "textures/jk2/force_push.jpg";
		idFileLocal		 existing(
			fileSystem->OpenExplicitFileRead( fileSystem->RelativePathToOSPath( output, "fs_savepath" ) ) );
		if ( !OpenSources( args.Argv( 2 ), assets ) || !assets.Find( "gfx/effects/force_push.jpg", ref ) ||
			 !assets.Read( ref, bytes, 1024u * 1024u ) || !bytes.Num( ) || static_cast<idFile *>( existing ) != NULL ||
			 fileSystem->ReadFile( output + ".pending", NULL ) >= 0 ||
			 !PublishGeneratedFile( output, bytes.Ptr( ), bytes.Num( ) ) ) {
			common->Warning( "jkxQ3Convert: failed to export Force puff" );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-force-crystal" ) == 0 ) {
		ExportJK2ForceCrystal( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-saber" ) == 0 ) {
		ExportJK2PlayerSaber( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-saber-directions" ) == 0 ) {
		ExportJK2DirectionalSaber( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-saber-styles" ) == 0 ) {
		ExportJK2SaberStyles( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 4 && !idStr::Icmp( args.Argv( 1 ), "jk2-kyle-presentation" ) &&
		 !idStr::Icmp( args.Argv( 3 ), "--mesh-only" ) ) {
		idList<idStr> owned;
		ExportSkeletal( args.Argv( 2 ), "models/players/kyle/model.glm", "models/players/_humanoid/_humanoid.gla",
						"kyle_gameplay", NULL, NULL, "models/players/kyle/model_default.skin", 0.0f, false, &owned,
						NULL, NULL, NULL, 1, false, NULL, true, false, true );
		if ( owned.FindIndex( "models/jk2/kyle_gameplay.md5mesh" ) >= 0 ) {
			common->Printf( "jkxQ3Convert: refreshed kyle_gameplay mesh\n" );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-kyle-presentation" ) == 0 ) {
		ExportJK2KylePresentation( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-weapon-presentation" ) == 0 ) {
		ExportJK2WeaponPresentation( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-player-bryar" ) == 0 ) {
		ExportJK2PlayerBryar( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-force-audio" ) == 0 ) {
		ExportJK2ForceAudio( args.Argv( 2 ) );
		return true;
	}
	return false;
}
