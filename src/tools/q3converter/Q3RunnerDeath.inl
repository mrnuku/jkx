// Copyright (C) 2026 JKX
// The probe's timeout and independent Artus debris share the small
// smoke graph. Each moving piece owns its own distance sampler.
static bool RunnerSmokeTrail( flybyMedia_t &media, const runnerStage_t &stage, const idStr &smoke, bool arena ) {
	const bool	  smallTrail = !stage.emitFx.Icmp( "emitter/small_smoke_trail" );
	runnerStage_t trail[ 2 ];
	int			  count;
	if ( !stage.emits || ( !smallTrail && stage.emitFx.Icmp( "emitter/smoke_trail" ) ) ||
		 !ReadRunnerGraph( media.assets, "effects/" + stage.emitFx + ".efx", trail, count, media.work ) ||
		 count != ( smallTrail ? 2 : 1 ) ) {
		return false;
	}
	idStr plume = "effect " + smoke + "\n{\nsize 128\n";
	for ( int j = 0; j < count; ++j ) {
		const char *suffix = !smallTrail ? "_steam" : j ? "_fire" : "_soot";
		const char *shader = !smallTrail ? "gfx/misc/steam" : j ? "effects/fire" : "gfx/misc/black_smoke";
		const char *image  = !smallTrail ? "gfx/misc/steam.jpg"
							 : j		 ? "gfx/effects/fire.jpg"
										 : "gfx/effects/black_smoke.tga";
		if ( trail[ j ].refCount != 1 || trail[ j ].refs[ 0 ].Icmp( shader ) ||
			 !media.Image( suffix, image, trail[ j ].alpha ) ) {
			return false;
		}
		RunnerParticle( plume, trail[ j ], j, media.root + suffix, arena );
	}
	plume += "}\n";
	return PublishSceneMedia( smoke + ".fx", plume.c_str( ), plume.Length( ), media.output, media.owned );
}

static bool ExportRunnerChunks( const char *base, assetSet_t &assets, const idStr &root, const char *path,
								uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	flybyMedia_t  media = { assets, work, output, owned, root, "", "", "" };
	runnerStage_t stages[ 1 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, true ) || count != 1 ) {
		return false;
	}
	runnerStage_t &stage = stages[ 0 ];
	const bool	   rock	 = outputNamespace.academy;
	if ( !stage.model || !stage.physics || !stage.expensivePhysics || stage.impactKills || stage.death ||
		 stage.refCount != 2 || stage.emits == rock || !RunnerTraceCube( stage.mins, stage.maxs ) ||
		 stage.absoluteVelocity != rock || !RunnerWorldVelocity( stage.absoluteAccel, stage.acceleration ) ) {
		return false;
	}
	for ( int i = 0; i < stage.refCount; ++i ) {
		const char *model = rock ? "models/chunks/rock/rock1_%d.md3" : "models/chunks/generic/chunks_%d.md3";
		if ( stage.refs[ i ].Icmp( va( model, i + 1 ) ) ||
			 !ExportStaticMd3( base, stage.refs[ i ], NULL, &owned, NULL, NULL, true ) ) {
			return false;
		}
	}
	const idStr name   = "effects/" + root;
	const idStr bounce = va( "impact { bounce %g,%g ", stage.bounce[ 0 ], stage.bounce[ 1 ] );
	idStr		binding;
	if ( rock ) {
		// Academy uses absoluteVel with no authored acceleration. Keep
		// the spawn offset local and the downward gravity world-aligned.
		stage.absoluteAccel = true;
		runnerStage_t impact[ 3 ];
		if ( stage.impactFx.Icmp( "chunks/rockimpact" ) ||
			 !ReadRunnerGraph( assets, "effects/" + stage.impactFx + ".efx", impact, count, work ) || count != 3 ||
			 !impact[ 2 ].sound || impact[ 2 ].refCount != 1 ) {
			return false;
		}
		media.effects = "effect " + name + "_impact\n{\nsize 256\n";
		idDict images;
		for ( int i = 0; i < 2; ++i ) {
			if ( impact[ i ].refCount != 1 || !impact[ i ].alpha ||
				 impact[ i ].refs[ 0 ].Icmp( i ? "gfx/misc/dotfill_a" : "gfx/effects/alpha_smoke" ) ||
				 !RunnerExplosionParticle( media, impact[ i ], i, images, false, "" ) ) {
				return false;
			}
		}
		if ( !RunnerExplosionSound( media, impact[ 2 ], 2, false ) ) {
			return false;
		}
		media.effects += "}\n";
		binding = va( "ravenTraceCube %g\n", stage.maxs[ 0 ] );
		binding += bounce + "effect \"" + name + "_impact\" }\n";
	} else {
		const idStr smoke = name + "_small";
		if ( !stage.impactFx.IsEmpty( ) || stage.emitFx.Icmp( "emitter/small_smoke_trail" ) ||
			 !RunnerSmokeTrail( media, stage, smoke, false ) ) {
			return false;
		}
		binding = va( "ravenEmitter %g %g,%g %g,%g \"%s\"\n", stage.maxs[ 0 ], stage.density[ 0 ], stage.density[ 1 ],
					  stage.variance[ 0 ], stage.variance[ 1 ], smoke.c_str( ) );
		binding += bounce + "}\n";
	}
	media.effects += "effect " + name + "\n{\nsize 4096\n";
	RotorPrimitive( media.effects, stage, 0, stage.refs[ 0 ], false, binding );
	media.effects += "}\n";
	return media.Publish( true );
}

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
		 !landing[ 0 ].sound || landing[ 0 ].refCount != 1 ||
		 head[ 1 ].lessAttenuation != pieces[ 1 ].lessAttenuation ||
		 !RunnerAudio( assets, root + "_boom", head[ 1 ].refs, 1, arena, head[ 1 ].lessAttenuation, media.sounds, work,
					   output, owned ) ||
		 !RunnerAudio( assets, root + "_land", landing[ 0 ].refs, 1, arena, landing[ 0 ].lessAttenuation, media.sounds,
					   work, output, owned ) ) {
		return false;
	}
	idStr land = "effect " + name + "_land\n{\n";
	RunnerSound( land, landing[ 0 ], root + "_land" );
	land += "}\n";
	if ( !PublishSceneMedia( name + "_land.fx", land.c_str( ), land.Length( ), output, owned ) ) {
		return false;
	}
	for ( int i = 0; i < 2; ++i ) {
		const runnerStage_t &stage = i ? pieces[ 0 ] : head[ 0 ];
		if ( !stage.physics || stage.impactKills ) {
			return false;
		}
		const int half = i ? 1 : 10;
		for ( int j = 0; j < 6; ++j ) {
			if ( stage.mins[ j ] != -half || stage.maxs[ j ] != half ) {
				return false;
			}
		}
		const idStr smoke = name + ( i ? "_small" : "_smoke" );
		if ( !RunnerSmokeTrail( media, stage, smoke, arena ) ) {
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
		idStr		binding = va( "ravenEmitter %d %g,%g %g,%g \"%s\"\n", half, stage.density[ 0 ], stage.density[ 1 ],
								  stage.variance[ 0 ], stage.variance[ 1 ], smoke.c_str( ) );
		binding += va( "impact { bounce %g,%g ", stage.bounce[ 0 ], stage.bounce[ 1 ] );
		if ( !i ) {
			binding += "effect \"" + name + "_land\" ";
		}
		binding += "}\n";
		if ( !i ) {
			binding += "timeout { effect \"" + name + "_death\" }\n";
		}
		RotorPrimitive( fx, stage, 0, stage.refs[ 0 ], arena, binding );
		RunnerSound( fx, i ? pieces[ 1 ] : head[ 1 ], root + "_boom" );
		fx += "}\n";
		if ( !i ) {
			media.effects = fx;
		} else if ( !PublishSceneMedia( child + ".fx", fx.c_str( ), fx.Length( ), output, owned ) ) {
			return false;
		}
	}
	return media.Publish( true );
}
