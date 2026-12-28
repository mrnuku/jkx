// Copyright (C) 2026 JKX
static bool DispatchActorCommand( const idCmdArgs &args ) {
	if ( ( args.Argc( ) == 4 || args.Argc( ) == 5 ) && !idStr::Icmp( args.Argv( 1 ), "script-clips" ) ) {
		assetSet_t assets;
		idStrList clips;
		const char *map = idStr::Cmp( args.Argv( 2 ), "*" ) ? args.Argv( 2 ) : NULL;
		const char *actor = args.Argc( ) == 5 ? args.Argv( 4 ) : NULL;
		scriptClips_t scan( assets, outputNamespace.academy, actor );
		if ( !OpenSources( args.Argv( 3 ), assets ) || !scan.Discover( map, clips ) ) {
			common->Warning( "jkxQ3Convert: animation discovery failed for %s", args.Argv( 2 ) );
			return true;
		}
		for ( int i = 0; i < clips.Num( ); ++i ) {
			common->Printf( "script-clips %s %s %s\n", args.Argv( 2 ), actor ? actor : "*", clips[ i ].c_str( ) );
		}
		common->Printf( "jkxQ3Convert: %d animation dependencies for %s\n", clips.Num( ), args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-jan-gameplay" ) == 0 ) {
		ExportJK2JanGameplay( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-jan-crouch" ) == 0 ) {
		ExportJK2JanCrouch( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-jan-lift" ) == 0 ) {
		ExportJK2JanLift( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-jan-armed" ) == 0 ) {
		ExportJK2JanArmed( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-base-lab-miners" ) == 0 ) {
		ExportJK2LabMiners( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-anatomical-stormtrooper" ) == 0 ) {
		ExportJK2AnatomicalStormtrooper( args.Argv( 2 ) );
		return true;
	}
	if ( ( args.Argc( ) == 3 || ( args.Argc( ) == 4 && !idStr::Icmp( args.Argv( 3 ), "--definition-only" ) ) ) &&
		 !idStr::Icmp( args.Argv( 1 ), "jk2-shuttle-guards" ) ) {
		ExportJK2ShuttleGuards( args.Argv( 2 ), args.Argc( ) == 4 );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-cinematic-hand-props" ) == 0 ) {
		ExportJK2CinematicHandProps( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-cinematic3-actors" ) == 0 ) {
		ExportJK2Cinematic3Actors( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-cinematic2-actors" ) == 0 ) {
		ExportJK2Cinematic2Actors( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-facial-poses" ) == 0 ) {
		ExportJK2FacePoses( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-gameplay-facial-poses" ) == 0 ) {
		ExportJK2FacePoses( args.Argv( 2 ), true );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "jk2-bridge-actors" ) == 0 ) {
		ExportJK2BridgeActors( args.Argv( 2 ) );
		return true;
	}
	if ( ( args.Argc( ) == 3 || ( args.Argc( ) == 4 && !idStr::Cmp( args.Argv( 3 ), "--batch" ) ) ) &&
		 idStr::Icmp( args.Argv( 1 ), "jk2-crawl" ) == 0 ) {
		ExportJK2Crawl( args.Argv( 2 ), args.Argc( ) == 4 );
		return true;
	}
	if ( ( args.Argc( ) == 3 || ( args.Argc( ) == 4 && !idStr::Cmp( args.Argv( 3 ), "--batch" ) ) ) &&
		 idStr::Icmp( args.Argv( 1 ), "jk2-objectives" ) == 0 ) {
		ExportJK2ObjectivePresentation( args.Argv( 2 ), args.Argc( ) == 4 );
		return true;
	}
	return false;
}
