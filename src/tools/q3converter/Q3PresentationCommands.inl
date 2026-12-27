static bool DispatchPresentationCommand( const idCmdArgs &args ) {
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "bolt-effects" ) ) {
		assetSet_t assets;
		idStrList  owned;
		uint64_t   work	  = ConversionContext( ).limits.maximumReferences;
		uint64_t   output = ConversionContext( ).limits.memoryLimit;
		if ( !OpenSources( args.Argv( 2 ), assets ) || !ExportBoltCone( assets, false, work, output, owned ) ||
			 !ExportBoltCone( assets, true, work, output, owned ) ||
			 !ExportLightCone( assets, true, work, output, owned ) ||
			 ( outputNamespace.academy && !ExportLightCone( assets, false, work, output, owned ) ) ||
			 !StageCampaignOutputs( owned ) ) {
			for ( int i = 0; i < owned.Num( ); ++i ) {
				fileSystem->RemoveFileChecked( owned[ i ] );
			}
			common->Warning( "jkxQ3Convert: incomplete bolt effects for %s", outputNamespace.assets );
		} else {
			common->Printf( "jkxQ3Convert: exported %s bolt effects\n", outputNamespace.assets );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-classic-datapad" ) == 0 ) {
		ExportClassicDatapad( args.Argv( 2 ) );
		return true;
	}
	if ( outputNamespace.academy && args.Argc( ) == 4 && !idStr::Cmp( args.Argv( 1 ), "weapon-view" ) ) {
		const bool pistol = !idStr::Cmp( args.Argv( 3 ), "blaster_pistol" );
		if ( !pistol && idStr::Cmp( args.Argv( 3 ), "concussion" ) ) {
			common->Warning( "jkxQ3Convert: unknown Academy weapon view" );
			return true;
		}
		idList<idStr> files;
		if ( ExportTaggedWeaponView( args.Argv( 2 ), pistol ? JK3_VIEW_PISTOL : JK3_VIEW_CONCUSSION, &files ) ) {
			for ( int i = 0; i < files.Num( ); ++i ) {
				common->Printf( "jkxQ3Convert: weapon view output %s\n", files[ i ].c_str( ) );
			}
		}
		return true;
	}
	if ( !outputNamespace.academy && args.Argc( ) == 3 && !idStr::Cmp( args.Argv( 1 ), "galak-mech-model" ) ) {
		assetSet_t assets;
		if ( !OpenSources( args.Argv( 2 ), assets ) || !ExportGalakMech( assets ) ) {
			common->Warning( "jkxQ3Convert: missing Outcast Galak Mech library" );
		}
		return true;
	}
	if ( !outputNamespace.academy && args.Argc( ) == 3 && !idStr::Cmp( args.Argv( 1 ), "walker-model" ) ) {
		assetSet_t assets;
		if ( !OpenSources( args.Argv( 2 ), assets ) || !ExportLegacyWalker( assets ) ) {
			common->Warning( "jkxQ3Convert: missing Outcast walker library" );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Cmp( args.Argv( 1 ), "movement-media" ) ) {
		assetSet_t assets;
		if ( !OpenSources( args.Argv( 2 ), assets ) || !ExportMovementMedia( assets, outputNamespace.academy ) ) {
			common->Warning( "jkxQ3Convert: incomplete movement media" );
		} else {
			common->Printf( "jkxQ3Convert: movement media complete\n" );
		}
		return true;
	}
	// Both games ship death_smoke. Use the selected title's patch order even
	// though the shared importer lives with the Academy campaign assets.
	const bool disintegration = args.Argc( ) == 4 && !idStr::Cmp( args.Argv( 3 ), "disintegration" );
	if ( ( outputNamespace.academy || disintegration ) && args.Argc( ) >= 4 &&
		 !idStr::Cmp( args.Argv( 1 ), "campaign-assets" ) ) {
		const char *title = outputNamespace.academy ? "Academy" : "Outcast";
		assetSet_t assets;
		idList<idStr> owned;
		uint64_t	  work	 = bspSettings_t( ).maximumReferences;
		uint64_t	  output = 32u * 1024u * 1024u;
		if ( !OpenSources( args.Argv( 2 ), assets ) ||
			 ( !idStr::Cmp( args.Argv( 3 ), "duelists" ) &&
			   ( !ExportAcademyProbeExplosion( args.Argv( 2 ), assets, "jk3/explosions/probeexplosion1", false, work,
											   output, owned ) ||
				 !ExportDroidExplosion( assets, "jk3/explosions/droidexplosion1", "explosions/droidexplosion1", false,
										work, output, owned ) ) ) ||
			 !ExportAcademyCampaign( assets, args ) || !StageCampaignOutputs( owned ) ||
			 ( !idStr::Cmp( args.Argv( 3 ), "arsenal" ) &&
			   ( !ExportAcademyWalkerRocket( args.Argv( 2 ), assets ) || !ExportRepeaterOrb( assets ) ) ) ) {
			for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
				fileSystem->RemoveFileChecked( owned[ i ] );
			}
			common->Warning( "jkxQ3Convert: %s campaign export failed for %s", title, args.Argv( 3 ) );
		} else {
			common->Printf( "jkxQ3Convert: %s campaign export complete %s\n", title, args.Argv( 3 ) );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && outputNamespace.academy && !idStr::Icmp( args.Argv( 1 ), "jk3-punch" ) ) {
		assetSet_t	  assets;
		if ( !OpenSources( args.Argv( 2 ), assets ) || !ExportPunchImpacts( assets ) ) {
			common->Warning( "jkxQ3Convert: incomplete Academy punch impact" );
		} else {
			common->Printf( "jkxQ3Convert: exported Academy punch impact\n" );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && outputNamespace.academy && !idStr::Icmp( args.Argv( 1 ), "jk3-gas-cloud" ) ) {
		assetSet_t			  assets;
		assetReference_t	  source;
		idList<unsigned char> bytes;
		const idStr			  image = outputNamespace.Assets( "textures" ) + "noghri_cloud.jpg";
		if ( fileSystem->ReadFile( image, NULL ) >= 0 || !OpenSources( args.Argv( 2 ), assets ) ||
			 !assets.Find( "gfx/effects/wcloud.jpg", source ) || !assets.Read( source, bytes, 1024u * 1024u ) ||
			 !PublishGeneratedFile( image, bytes.Ptr( ), bytes.Num( ) ) ) {
			common->Warning( "jkxQ3Convert: could not export Noghri gas cloud" );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "body-effects" ) ) {
		assetSet_t assets;
		if ( !OpenSources( args.Argv( 2 ), assets ) || !ExportPowerBody( assets ) ) {
			common->Warning( "jkxQ3Convert: could not export body effects" );
		} else {
			common->Printf( "jkxQ3Convert: body effects complete\n" );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 1 ), "hit-feedback" ) ) {
		assetSet_t assets;
		if ( !OpenSources( args.Argv( 2 ), assets ) || !ExportHitFeedback( assets ) ) {
			common->Warning( "jkxQ3Convert: could not export hit feedback" );
		} else {
			common->Printf( "jkxQ3Convert: hit feedback complete\n" );
		}
		return true;
	}
	if ( ( args.Argc( ) == 3 || args.Argc( ) == 4 ) && outputNamespace.academy &&
		 !idStr::Icmp( args.Argv( 1 ), "jk3-classic-hud" ) ) {
		ExportAcademyHud( args.Argv( 2 ), args.Argv( 3 ) );
		return true;
	}
	if ( ( args.Argc( ) == 3 || args.Argc( ) == 4 ) && idStr::Icmp( args.Argv( 1 ), "jk2-classic-hud" ) == 0 ) {
		ExportClassicHud( args.Argv( 2 ), args.Argv( 3 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-light-amp-goggles" ) == 0 ) {
		ExportJK2LightAmpGoggles( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-turret-audio" ) == 0 ) {
		ExportJK2TurretAudio( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-bridge-crate" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/nar_shaddar/crate_xplode.md3", "base_bridge_crate" );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-crystal" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), "models/map_objects/kejim/inc_mod.md3", "base_cutter_crystal" );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-security" ) == 0 ) {
		ExportJK2BaseSecurity( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-e11-view" ) == 0 ) {
		ExportTaggedWeaponView( args.Argv( 2 ), JK2_VIEW_E11 );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-bryar-view" ) == 0 ) {
		ExportTaggedWeaponView( args.Argv( 2 ), JK2_VIEW_BRYAR );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-default-imperial" ) == 0 ) {
		ExportJK2DefaultImperial( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 2 && idStr::Icmp( args.Argv( 1 ), "jk2-post-booth" ) == 0 ) {
		ExportJK2PostBooth( );
		return true;
	}
	if ( ( args.Argc( ) == 4 || args.Argc( ) == 5 ) && idStr::Icmp( args.Argv( 1 ), "md3-model" ) == 0 ) {
		ExportStaticMd3( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), NULL, NULL, NULL, args.Argc( ) == 4 );
		return true;
	}
	return false;
}
