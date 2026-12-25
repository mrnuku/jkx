static bool DispatchWorldCommand( const idCmdArgs &args ) {
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-humanoid-af" ) == 0 ) {
		ExportJK2HumanoidAF( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 &&
		 ( !idStr::Icmp( args.Argv( 1 ), "jk2-score" ) || !idStr::Icmp( args.Argv( 1 ), "jk3-score" ) ) ) {
		ExportCampaignScore( args.Argv( 2 ), !idStr::Icmp( args.Argv( 1 ), "jk3-score" ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-security-cameras" ) == 0 ) {
		ExportJK2SecurityCameras( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-interrogator-media" ) == 0 ) {
		ExportJK2InterrogatorMedia( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "jk2-turret-impact-images" ) ) {
		ExportJK2TurretImpactImages( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-probe-debris" ) == 0 ) {
		ExportJK2ProbeDebris( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-mine-media" ) == 0 ) {
		ExportJK2MineMedia( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-mark-media" ) == 0 ) {
		ExportJK2MarkMedia( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-remote-media" ) == 0 ) {
		ExportOutcastRemote( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-probe-media" ) == 0 ) {
		ExportJK2ProbeMedia( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-medium-explosion" ) == 0 ) {
		ExportJK2MediumExplosion( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-gonk" ) == 0 ) {
		ExportJK2Gonk( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-anim-sounds" ) == 0 ) {
		ExportJK2AnimationSounds( args.Argv( 2 ), false );
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "jk2-victory" ) ) {
		ExportJK2AnimationSounds( args.Argv( 2 ), true );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-npc-footsteps" ) == 0 ) {
		ExportJK2Footsteps( args.Argv( 2 ), false );
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "jk2-mp-splashes" ) ) {
		ExportJK2Footsteps( args.Argv( 2 ), true );
		return true;
	}
	if ( args.Argc( ) == 3 || ( args.Argc( ) == 4 && idStr::Cmp( args.Argv( 3 ), "refresh" ) == 0 ) ) {
		for ( const npcVoiceBundle_t &bundle : npcVoiceBundles ) {
			if ( idStr::Icmp( args.Argv( 1 ), bundle.command ) == 0 ) {
				ExportJK2NpcVoices( args.Argv( 2 ), bundle, args.Argc( ) == 4 );
				return true;
			}
		}
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-sentry-sounds" ) == 0 ) {
		ExportJK2SentrySounds( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-sentry-model" ) == 0 ) {
		ExportJK2SentryModel( args.Argv( 2 ) );
		return true;
	}
	if ( ( args.Argc( ) == 3 || ( args.Argc( ) == 4 && !idStr::Cmp( args.Argv( 3 ), "--actor-only" ) ) ) &&
		 !idStr::Icmp( args.Argv( 1 ), "jk2-base-mouse" ) ) {
		ExportJK2BaseMouse( args.Argv( 2 ), args.Argc( ) == 4 );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-core-beam" ) == 0 ) {
		ExportFixedBeamAsset( args.Argv( 2 ), true );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-force-lightning" ) == 0 ) {
		ExportForceLightningAsset( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "fixed-beam-assets" ) == 0 ) {
		ExportFixedBeamAsset( args.Argv( 2 ) );
		return true;
	}
	if ( ( args.Argc( ) == 3 || ( args.Argc( ) == 4 && !idStr::Cmp( args.Argv( 3 ), "--definition-only" ) ) ) &&
		 !idStr::Icmp( args.Argv( 1 ), "jk2-base-ceiling-turret" ) ) {
		ExportJK2BaseCeilingTurret( args.Argv( 2 ), args.Argc( ) == 4 );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-tube-effects" ) == 0 ) {
		ExportJK2BaseTubeEffects( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-fuel-jets" ) == 0 ) {
		ExportJK2PostFuelJets( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-hall-trail" ) == 0 ) {
		ExportJK2PostHallTrail( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-hall-steam" ) == 0 ) {
		ExportJK2PostHallSteam( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-coolant-steam" ) == 0 ) {
		ExportJK2BaseCoolantSteam( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-reticles" ) == 0 ) {
		ExportJK2Reticles( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-bacta" ) == 0 ) {
		ExportJK2Bacta( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-cargo-assets" ) == 0 ) {
		ExportJK2Cargo( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-rack-items" ) == 0 ) {
		ExportJK2RackItems( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-floor-stations" ) == 0 ) {
		ExportJK2FloorStations( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-shield-pickups" ) == 0 ) {
		ExportJK2ShieldPickups( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-tripmine" ) == 0 ) {
		ExportMapMine( args.Argv( 2 ), NULL );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-cinematic-crystal" ) == 0 ) {
		idList<idStr> owned;
		if ( ExportStaticMd3( args.Argv( 2 ), "models/map_objects/cinematics/crystal2.md3", "base_cinematic_crystal",
							  &owned ) &&
			 !ExportStaticMd3( args.Argv( 2 ), "models/map_objects/cinematics/crystal3.md3", "base_desk_crystal" ) ) {
			for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
				if ( !fileSystem->RemoveFileChecked( owned[ i ].c_str( ) ) ) {
					common->Warning( "jkxQ3Convert: cannot remove failed crystal asset '%s'", owned[ i ].c_str( ) );
				}
			}
		}
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-cutter-machine" ) == 0 ) {
		idList<idStr> owned;
		if ( ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/cutter.md3", "base_cutter_machine", &owned ) &&
			 !ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/cutter_u1.md3",
							   "base_cutter_machine_used" ) ) {
			for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
				if ( !fileSystem->RemoveFileChecked( owned[ i ].c_str( ) ) ) {
					common->Warning( "jkxQ3Convert: cannot remove failed cutter asset '%s'", owned[ i ].c_str( ) );
				}
			}
		}
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-crystal-break" ) == 0 ) {
		ExportJK2CrystalBreak( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-generator" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/generator.md3", "base_generator" );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-radar-dish" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/dish.md3", "post_radar_dish" );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-generator-sparks" ) == 0 ) {
		ExportGeneratorSparks( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-post-generator" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/generator_big.md3", "post_generator" );
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/generator_big_d1.md3", "post_generator_wreck" );
		ExportGeneratorSparks( args.Argv( 2 ) );
		return true;
	}
	return false;
}
