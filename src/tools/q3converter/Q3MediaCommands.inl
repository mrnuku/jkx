// Copyright (C) 2026 JKX
#include "Q3Relief.inl"
static bool DispatchMediaCommand( const idCmdArgs &args ) {
	if ( !idStr::Icmp( args.Argv( 1 ), "relief" ) ) {
		if ( args.Argc( ) != 5 || !ExportReliefSample( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ) ) ) {
			common->Warning( "jkxQ3Convert relief <texture.jpg> <wood|bark|leaves|blocks|rock> <sample> failed" );
		} else {
			common->Printf( "Exported relief sample %s\n", args.Argv( 4 ) );
		}
		return true;
	}
	if ( args.Argc( ) == 5 && idStr::Icmp( args.Argv( 1 ), "roq" ) == 0 ) {
		ExportRoq( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ) );
		return true;
	}
	if ( idStr::Icmp( args.Argv( 1 ), "proc-area" ) == 0 &&
		 ( args.Argc( ) == 7 || ( args.Argc( ) == 8 && idStr::Icmp( args.Argv( 7 ), "bounds" ) == 0 ) ) ) {
		ProcAreaInfo( args );
		return true;
	}
	if ( args.Argc( ) == 6 && idStr::Icmp( args.Argv( 1 ), "skeletal-markers" ) == 0 ) {
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argv( 5 ), NULL, NULL, NULL, 0.0f, false,
						NULL, NULL, NULL, NULL, 1, false, NULL, false, false, false, true );
		return true;
	}
	if ( args.Argc( ) == 5 && idStr::Icmp( args.Argv( 1 ), "skeletal-tags" ) == 0 ) {
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), NULL );
		return true;
	}
	if ( ( args.Argc( ) == 6 || args.Argc( ) == 7 ) && idStr::Icmp( args.Argv( 1 ), "jk2-npc-animations" ) == 0 ) {
		const bool anatomical = args.Argc( ) == 7;
		if ( anatomical && idStr::Icmp( args.Argv( 6 ), "anatomical" ) != 0 ) {
			common->Warning( "jkxQ3Convert: expected anatomical NPC animation option" );
			return true;
		}
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argv( 5 ), NULL, NULL, NULL, 0.0f, false,
						NULL, NULL, NULL, NULL, 1, false, NULL, anatomical, true );
		return true;
	}
	if ( ( args.Argc( ) == 7 || args.Argc( ) == 8 ) && idStr::Icmp( args.Argv( 1 ), "skeletal-skin" ) == 0 ) {
		const bool contactTag = args.Argc( ) == 8 && !idStr::Icmp( args.Argv( 7 ), "contact-tag" );
		const bool portrait	  = args.Argc( ) == 8 && !idStr::Icmp( args.Argv( 7 ), "portrait" );
		const bool actorFill  = args.Argc( ) == 8 && !contactTag;
		const bool slots	  = actorFill && outputNamespace.academy && !idStr::Icmp( args.Argv( 7 ), "actor-slots" );
		if ( actorFill && !portrait && !slots && idStr::Icmp( args.Argv( 7 ), "actor-fill" ) != 0 ) {
			common->Warning( "jkxQ3Convert: expected actor-fill skeletal skin option" );
			return true;
		}
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argv( 6 ), NULL, NULL, args.Argv( 5 ),
						0.0f, actorFill, NULL, NULL, NULL, NULL, 1, false, NULL,
						outputNamespace.academy &&
							!idStr::Icmp( args.Argv( 4 ), "models/players/_humanoid/_humanoid.gla" ),
						false, false, false, contactTag, portrait, 1.0f, NULL, slots );
		return true;
	}
	if ( args.Argc( ) >= 7 && args.Argc( ) <= 9 && idStr::Icmp( args.Argv( 1 ), "skeletal-clip" ) == 0 ) {
		const bool anatomical = args.Argc( ) >= 8 && idStr::Icmp( args.Argv( args.Argc( ) - 1 ), "anatomical" ) == 0;
		if ( args.Argc( ) == 9 && !anatomical ) {
			common->Warning( "jkxQ3Convert: expected anatomical after root speed" );
			return true;
		}
		long speed = 0;
		if ( args.Argc( ) - int( anatomical ) == 8 ) {
			const char *arg = args.Argv( 7 );
			char	   *end;
			speed = strtol( arg, &end, 10 );
			if ( end == arg || *end != '\0' || speed < 0 || speed > 2000 ) {
				common->Warning( "jkxQ3Convert: invalid skeletal root speed" );
				return true;
			}
		}
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argv( 5 ), NULL, args.Argv( 6 ), NULL,
						float( speed ), false, NULL, NULL, NULL, NULL, 1, false, NULL, anatomical );
		return true;
	}
	if ( args.Argc( ) == 9 && idStr::Icmp( args.Argv( 1 ), "skeletal-anim" ) == 0 ) {
		int clip[ 3 ];
		for ( int i = 0; i < 3; ++i ) {
			const char *arg = args.Argv( 6 + i );
			char	   *end;
			const long	value = strtol( arg, &end, 10 );
			if ( end == arg || *end != '\0' || value < 0 || value > 100000 ) {
				common->Warning( "jkxQ3Convert: invalid skeletal animation range or rate" );
				return true;
			}
			clip[ i ] = int( value );
		}
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argv( 5 ), clip );
		return true;
	}
	if ( args.Argc( ) == 6 && idStr::Icmp( args.Argv( 1 ), "skeletal-mesh" ) == 0 ) {
		ExportSkeletal( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argv( 5 ) );
		return true;
	}
	if ( args.Argc( ) == 5 && idStr::Icmp( args.Argv( 1 ), "sound" ) == 0 ) {
		ExportIcarusSound( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ) );
		return true;
	}
	if ( ( args.Argc( ) == 5 || ( args.Argc( ) == 6 && idStr::Cmp( args.Argv( 5 ), "actor-spawn" ) == 0 ) ) &&
		 idStr::Icmp( args.Argv( 1 ), "icarus-translate" ) == 0 ) {
		IcarusTranslate( args.Argv( 2 ), args.Argv( 3 ), args.Argv( 4 ), args.Argc( ) == 6 );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "icarus-library" ) == 0 ) {
		assetSet_t assets;
		if ( !OpenSources( args.Argv( 2 ), assets ) || !CampaignLibrary( assets ).Export( assets, false ) ) {
			common->Warning( "ICARUS library export failed" );
		}
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "icarus-audit" ) == 0 ) {
		IcarusAudit( args.Argv( 2 ) );
		return true;
	}
	if ( args.Argc( ) == 4 && idStr::Icmp( args.Argv( 1 ), "icarus-map-info" ) == 0 ) {
		IcarusMapInfo( args.Argv( 2 ), args.Argv( 3 ) );
		return true;
	}
	if ( args.Argc( ) == 4 && idStr::Icmp( args.Argv( 1 ), "icarus-info" ) == 0 ) {
		IcarusInfo( args.Argv( 2 ), args.Argv( 3 ) );
		return true;
	}
	if ( args.Argc( ) == 6 && idStr::Icmp( args.Argv( 1 ), "material" ) == 0 ) {
		ConvertMaterial( args );
		return true;
	}
	if ( args.Argc( ) == 3 && idStr::Icmp( args.Argv( 1 ), "shader-info" ) == 0 ) {
		ShaderInfo( args );
		return true;
	}
	if ( args.Argc( ) == 7 && idStr::Icmp( args.Argv( 1 ), "light-overlap" ) == 0 ) {
		MakeLightOverlapVariant( args );
		return true;
	}
	return false;
}
