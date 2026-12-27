// AI_ImperialProbe only detaches a separate MD3 head. The stock GLM
// never requests this graph, but an explicit fx_runner can still name it.
static bool ExportRunnerHead( const char *base, assetSet_t &assets, const idStr &root, const char *path, bool arena,
							  uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	flybyMedia_t  media	 = { assets, work, output, owned, root, "", "", "" };
	const idStr	  prefix = outputNamespace.academy ? "chunks/" : "";
	const idStr	  name	 = "effects/" + root;
	runnerStage_t head[ 2 ], pieces[ 2 ], landing[ 1 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", head, count, work, true ) || count != 2 ||
		 !head[ 0 ].model || !head[ 0 ].death || head[ 0 ].refCount != 1 ||
		 head[ 0 ].refs[ 0 ].Icmp( "models/players/droids/probe_droid_head.md3" ) ||
		 head[ 0 ].deathFx.Icmp( prefix + "r5headsmall_chunks" ) ||
		 head[ 0 ].impactFx.Icmp( prefix + "r5d2headland" ) || head[ 0 ].emitFx.Icmp( "emitter/smoke_trail" ) ||
		 !head[ 1 ].sound || head[ 1 ].refCount != 1 ||
		 !ReadRunnerGraph( assets, "effects/" + head[ 0 ].deathFx + ".efx", pieces, count, work, true ) || count != 2 ||
		 !pieces[ 0 ].model || pieces[ 0 ].refCount != 2 || pieces[ 0 ].emitFx.Icmp( "emitter/small_smoke_trail" ) ||
		 !pieces[ 1 ].sound || pieces[ 1 ].refCount != 1 || pieces[ 1 ].refs[ 0 ].Icmp( head[ 1 ].refs[ 0 ] ) ||
		 !ReadRunnerGraph( assets, "effects/" + head[ 0 ].impactFx + ".efx", landing, count, work ) || count != 1 ||
		 !landing[ 0 ].sound || landing[ 0 ].refCount != 1 || !media.Audio( "_boom", head[ 1 ].refs[ 0 ] ) ||
		 !media.Audio( "_land", landing[ 0 ].refs[ 0 ] ) ) {
		return false;
	}
	const idStr land = "effect " + name + "_land\n{\nsound \"land\" { soundShader \"sound/" + root + "_land\" }\n}\n";
	if ( !PublishSceneMedia( name + "_land.fx", land.c_str( ), land.Length( ), output, owned ) ) {
		return false;
	}
	for ( int i = 0; i < 2; ++i ) {
		const runnerStage_t &stage = i ? pieces[ 0 ] : head[ 0 ];
		if ( !stage.physics || stage.impactKills || stage.density[ 0 ] != 8 || stage.density[ 1 ] != 8 ) {
			return false;
		}
		const int half = i ? 1 : 10;
		for ( int j = 0; j < 6; ++j ) {
			if ( stage.mins[ j ] != -half || stage.maxs[ j ] != half ) {
				return false;
			}
		}
		runnerStage_t trail[ 2 ];
		const idStr	  smoke = name + ( i ? "_small" : "_smoke" );
		if ( !ReadRunnerGraph( assets, "effects/" + stage.emitFx + ".efx", trail, count, work ) || count != i + 1 ) {
			return false;
		}
		idStr plume = "effect " + smoke + "\n{\nsize 128\n";
		for ( int j = 0; j < count; ++j ) {
			const char *suffix = !i ? "_steam" : j ? "_fire" : "_soot";
			const char *shader = !i ? "gfx/misc/steam" : j ? "effects/fire" : "gfx/misc/black_smoke";
			const char *image  = !i ? "gfx/misc/steam.jpg" : j ? "gfx/effects/fire.jpg" : "gfx/effects/black_smoke.tga";
			if ( trail[ j ].refCount != 1 || trail[ j ].refs[ 0 ].Icmp( shader ) ||
				 !media.Image( suffix, image, trail[ j ].alpha ) ) {
				return false;
			}
			RunnerParticle( plume, trail[ j ], j, root + suffix, arena );
		}
		plume += "}\n";
		if ( !PublishSceneMedia( smoke + ".fx", plume.c_str( ), plume.Length( ), output, owned ) ) {
			return false;
		}
		for ( int j = 0; j < stage.refCount; ++j ) {
			const idStr &member = stage.refs[ j ];
			if ( ( i && member.Icmp( va( "models/chunks/generic/chunks_%d.md3", j + 1 ) ) ) ||
				 !ExportStaticMd3( base, member, NULL, &owned, NULL, NULL, true ) ) {
				return false;
			}
		}
		const idStr child	= i ? name + "_death" : name;
		idStr		fx		= "effect " + child + "\n{\nsize 4096\n";
		idStr		binding = va( "ravenEmitter %d %g \"%s\"\n", half, stage.density[ 0 ], smoke.c_str( ) );
		// Academy campaign dampens a resting emitter faster than the two
		// arena clients and Outcast. Apply the rate once per presentation.
		if ( !arena && outputNamespace.academy ) {
			binding += "ravenSpinDamping 0.6\n";
		}
		if ( !arena ) {
			binding += "ravenImpact\n";
		}
		binding += va( "impact { bounce %g,%g ", stage.bounce[ 0 ], stage.bounce[ 1 ] );
		if ( !i ) {
			binding += "effect \"" + name + "_land\" ";
		}
		binding += "}\n";
		if ( !i ) {
			binding += "timeout { effect \"" + name + "_death\" }\n";
		}
		// The child chooses its mesh independently for each piece, not on
		// the killing contact which invokes the whole burst.
		for ( int j = 1; j < stage.refCount; ++j ) {
			binding += "ravenModel \"" + StaticModelPath( stage.refs[ j ], idVec3( 1, 1, 1 ) ) + "\"\n";
		}
		RotorPrimitive( fx, stage, 0, stage.refs[ 0 ], arena, binding );
		fx += "sound \"boom\" { soundShader \"sound/" + root + "_boom\" }\n}\n";
		if ( !i ) {
			media.effects = fx;
		} else if ( !PublishSceneMedia( child + ".fx", fx.c_str( ), fx.Length( ), output, owned ) ) {
			return false;
		}
	}
	return media.Publish( true );
}
