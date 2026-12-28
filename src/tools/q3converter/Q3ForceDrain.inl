// Copyright (C) 2026 JKX
// Both MP releases register these same graphs. Academy's drainwide_new
// is a separate, unregistered asset. Keep the two effects in separate files
// because native effect lookup resolves the declaration by its file name.
static bool ExportForceDrain( assetSet_t &assets, idStr &defs, uint64_t &work, uint64_t &output,
							  idList<idStr> &owned ) {
	const idStr root = "jk2/force_drain";
	idStr		materials;
	if ( !PanelImage( assets, root, "_line", "gfx/misc/blueline.jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_flash", "gfx/misc/lightningflash.jpg", "add", "vertexColor", materials, work,
					  output, owned ) ||
		 !PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) ) {
		return false;
	}
	for ( int i = 0; i < 2; ++i ) {
		const bool	  wide	 = i == 1;
		const char	 *member = wide ? "effects/mp/drainwide.efx" : "effects/mp/drain.efx";
		runnerStage_t stages[ 6 ];
		int			  count = 0;
		if ( !ReadRunnerGraph( assets, member, stages, count, work ) || count != 2 ) {
			return false;
		}
		const runnerStage_t &bolt  = stages[ 0 ];
		runnerStage_t		&flash = stages[ 1 ];
		if ( !bolt.electricity || bolt.traceEnd == wide || !bolt.grow || !bolt.taper || !bolt.branch ||
			 bolt.refCount != 1 || bolt.refs[ 0 ].Icmp( "gfx/misc/blueLine" ) || bolt.intensity[ 1 ] <= 0 ||
			 bolt.count[ 0 ] < 1 || bolt.count[ 1 ] > 4 || ( wide && bolt.origin2[ 0 ] <= 0 ) || flash.electricity ||
			 flash.light || flash.sound || flash.refCount != 1 || flash.refs[ 0 ].Icmp( "gfx/misc/lightningFlash" ) ) {
			return false;
		}

		const idStr effect = "effects/" + root + ( wide ? "_wide" : "" );
		idStr		fx	   = "effect " + effect + "\n{\n";
		fx += wide ? "size 1024\n" : "size 16384\n";
		// CElectricity reuses useBBox and useModel for growth and taper.
		// MP leaves the renderer's fork budget at zero. The linear size
		// stage omits its end value, retaining Raven's default radius one.
		fx += va( "spawner \"bolt\" { count %g,%g locked\nelectricity { ravenStep 20 grow taper intensity %g,%g "
				  "jitterRate 60 jitterSize 3,7,7 duration %g,%g blend add material \"%s_line\"\n"
				  "start { size { line %g,%g } ",
				  bolt.count[ 0 ], bolt.count[ 1 ], bolt.intensity[ 0 ], bolt.intensity[ 1 ], bolt.life[ 0 ] * 0.001f,
				  bolt.life[ 1 ] * 0.001f, root.c_str( ), bolt.size[ 0 ], bolt.size[ 1 ] );
		RunnerVector( fx, "tint", bolt.tint, "line" );
		if ( wide ) {
			RunnerVector( fx, "length", bolt.origin2 );
		} else {
			fx += "length { line 0,0,0,0,0,0 useEndOrigin } ";
		}
		fx += "}\nmotion { size { envelope linear } }\nend { size { line 1,1 } ";
		RunnerVector( fx, "tint", bolt.tintEnd, "line" );
		fx += "} } }\n";
		// CParticle leaves RGB biased to start without an interpolation flag.
		memcpy( flash.tintEnd, flash.tint, sizeof( flash.tint ) );
		RunnerParticle( fx, flash, 1, root + "_flash", true );
		fx += "}\n";
		if ( !PublishSceneMedia( effect + ".fx", fx.c_str( ), fx.Length( ), output, owned ) ) {
			return false;
		}
		defs += va( "\"%s\" \"%s\"\n", wide ? "fx_drain_wide" : "fx_drain", effect.c_str( ) );
	}
	return true;
}
