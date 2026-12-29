// Copyright (C) 2026 JKX
static void RunnerVector( idStr &fx, const char *key, const float *v, const char *domain = "box" ) {
	fx += va( "%s { %s %g,%g,%g,%g,%g,%g } ", key, domain, v[ 0 ], v[ 1 ], v[ 2 ], v[ 3 ], v[ 4 ], v[ 5 ] );
}

static void RunnerEnvelope( idStr &fx, const float *size, const float *tint, const float *fade ) {
	fx += va( "size { line %g,%g,%g,%g } fade { box %g,%g } ", size[ 0 ], size[ 0 ], size[ 1 ], size[ 1 ], fade[ 0 ],
			  fade[ 1 ] );
	RunnerVector( fx, "tint", tint );
}

static void RunnerImpactRule( idStr &fx, const runnerStage_t &stage, bool multiplayer ) {
	if ( !stage.physics ) {
		return;
	}
	if ( outputNamespace.academy ) {
		fx += !stage.expensivePhysics ? "ravenAcademyProbe "
			  : multiplayer			  ? "ravenImpactDecay "
									  : "ravenAcademyCampaign ";
	} else if ( multiplayer ) {
		fx += stage.expensivePhysics ? "ravenImpactSolid " : "ravenImpactProbeSolid ";
	} else {
		fx += stage.expensivePhysics ? "ravenImpact " : "ravenImpactProbe ";
	}
}

static void RunnerImpact( idStr &fx, const runnerStage_t &stage, const char *impact = NULL ) {
	if ( stage.physics && stage.impactKills ) {
		fx += impact ? va( "impact { remove 1 effect \"%s\" } ", impact ) : "impact { remove 1 } ";
	} else if ( stage.physics ) {
		// Retain the range so each birth owns its restitution across bounces.
		fx += va( "impact { bounce %g,%g } ", stage.bounce[ 0 ], stage.bounce[ 1 ] );
	}
}

static bool SpraySounds( flybyMedia_t &media, const runnerStage_t &stage ) {
	if ( !stage.sound || !stage.lessAttenuation || stage.refCount != 3 ||
		 !RunnerSoundPulse( stage.count[ 0 ], stage.count[ 1 ] ) ) {
		return false;
	}
	return RunnerAudio( media.assets, media.root + "_shot", stage.refs, stage.refCount, false, true, media.sounds,
						media.work, media.output, media.owned );
}

static void RunnerCull( idStr &fx, const runnerStage_t &stage ) {
	if ( stage.cull != 0 ) {
		fx += va( "%s %g ", outputNamespace.academy ? "ravenCampaignCullRange" : "ravenCullRange",
				  idMath::Fabs( stage.cull ) );
	}
}

static void RunnerBurst( idStr &fx, const runnerStage_t &stage, const char *prefix, int i );

static void RunnerSoundStage( idStr &fx, const runnerStage_t &stage, const idStr &shader, int voice = 0,
							  int voices = 1 ) {
	fx += outputNamespace.academy ? "sound \"pulse\" { ravenBurst ravenAcademyCount " : "sound \"pulse\" { ravenBurst ";
	RunnerCull( fx, stage );
	const runnerVoiceRange_t delay =
		RunnerVoiceRange( stage.delay[ 0 ], stage.delay[ 1 ], stage.evenDistribution, voice, voices );
	fx += va( "count %g,%g start %g,%g ", voices > 1 ? 1.0f : stage.count[ 0 ], voices > 1 ? 1.0f : stage.count[ 1 ],
			  delay.low * 0.001f, delay.high * 0.001f );
	fx += "soundShader \"" + shader + "\" }\n";
}

static void RunnerSound( idStr &fx, const runnerStage_t &stage, const idStr &shader, int voice = 0, int voices = 1 ) {
	RunnerSoundStage( fx, stage, "sound/" + shader, voice, voices );
}

static bool ExportRunnerSpray( assetSet_t &assets, const idStr &root, const char *path, int &choices, uint64_t &work,
							   uint64_t &output, idList<idStr> &owned ) {
	const bool	  green	 = !idStr::Icmp( path, "env/green_shot_spray" );
	const idStr	  member = idStr( "effects/" ) + path + ".efx";
	runnerStage_t stages[ 6 ];
	int			  count = 0;
	if ( !ReadRunnerGraph( assets, member, stages, count, work, true ) || count != ( green ? 2 : 1 ) ) {
		return false;
	}
	const runnerStage_t &tail = stages[ 0 ];
	if ( !tail.tail || !tail.physics || !tail.impactKills || !tail.alpha || !( tail.alphaCurve.flags & runnerCurve_t::NONLINEAR ) ||
		 tail.alphaCurve.parm[ 0 ] != tail.alphaCurve.parm[ 1 ] || tail.alphaCurve.parm[ 0 ] < 0 || tail.alphaCurve.parm[ 0 ] >= 100 ||
		 tail.refCount != 1 || tail.refs[ 0 ].Icmp( green ? "gfx/effects/greenShot" : "gfx/effects/blaster_blob" ) ) {
		return false;
	}
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	if ( !media.Image( "_shot", green ? "gfx/effects/green_shot.tga" : "gfx/effects/blaster_blob.tga", true ) ||
		 ( green && !SpraySounds( media, stages[ 1 ] ) ) ) {
		return false;
	}
	// CTail::CalcNewEndpoint draws back toward the previous position.
	// These straight, impact-killed bolts keep their collision sample at
	// the head. Fade starts only after the authored percentage of life.
	idStr bolt;
	RunnerBurst( bolt, tail, "bolt", 0 );
	bolt += va( "\nline { trailingLine ravenTail duration %g,%g ", tail.life[ 0 ] * 0.001f, tail.life[ 1 ] * 0.001f );
	char curve[ 96 ];
	tail.alphaCurve.Write( curve, true, tail.fade, tail.fadeEnd );
	bolt += curve;
	RunnerImpactRule( bolt, tail, false );
	RunnerImpact( bolt, tail );
	bolt += "material \"" + root + "_shot\"\nstart { ";
	RunnerVector( bolt, "position", tail.origin );
	RunnerVector( bolt, "velocity", tail.velocity );
	bolt += va( "size { line %g,%g } length { line %g,0,0,%g,0,0 } fade { box %g,%g } }\n", tail.size[ 0 ],
				tail.size[ 1 ], tail.length[ 0 ], tail.length[ 1 ], tail.fade[ 0 ], tail.fade[ 1 ] );
	bolt += va( "motion { fade { envelope linear } }\nend { fade { box %g,%g } }\n}\n}\n", tail.fadeEnd[ 0 ],
				tail.fadeEnd[ 1 ] );
	// A pulse lives far beyond the runner origin. Bound the full sampled
	// travel and both endpoints for visibility through the last frame.
	float travelSquared = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		const float extent = Max( idMath::Fabs( tail.origin[ axis ] ), idMath::Fabs( tail.origin[ axis + 3 ] ) );
		const float speed  = Max( idMath::Fabs( tail.velocity[ axis ] ), idMath::Fabs( tail.velocity[ axis + 3 ] ) );
		const float travel = extent + speed * Max( tail.life[ 0 ], tail.life[ 1 ] ) * 0.001f;
		travelSquared += travel * travel;
	}
	const float radius = idMath::Sqrt( travelSquared ) + Max( tail.length[ 0 ], tail.length[ 1 ] ) +
						 Max( tail.size[ 0 ], tail.size[ 1 ] );
	choices = 1;
	media.effects += "effect effects/" + root + va( "\n{\nsize %g\n", idMath::Ceil( radius ) ) + bolt;
	if ( green ) {
		RunnerSound( media.effects, stages[ 1 ], root + "_shot" );
	}
	media.effects += "}\n";
	return media.Publish( true );
}

static void RunnerSpriteMotion( idStr &fx, const runnerStage_t &stage, bool multiplayer ) {
	char text[ 96 ];
	if ( !stage.electricity ) {
		RunnerRotationText( text, stage.rotationDelta, outputNamespace.academy, multiplayer );
		fx += text;
	}
	if ( multiplayer && !outputNamespace.academy ) {
		fx += "ravenTruncateRGB\n";
	}
	stage.alphaCurve.Write( text, true, stage.fade, stage.fadeEnd );
	fx += text;
	stage.sizeCurve.Write( text, false, stage.size, stage.sizeEnd );
	fx += text;
	if ( stage.pairedTint ) {
		fx += "ravenPairedTint\n";
	}
	stage.rgbCurve.WriteRGB( text, stage.tint, stage.tintEnd, outputNamespace.academy && multiplayer );
	fx += text;
}

static void RunnerBurst( idStr &fx, const runnerStage_t &stage, const char *prefix, int i ) {
	// FxScheduler distributes a total count, even for very short intervals.
	const float interval = idMath::Fabs( stage.delay[ 1 ] - stage.delay[ 0 ] ) * 0.001f;
	// Relative particles need a current bolt matrix. FxScheduler adds a
	// millisecond to each due time without shortening the burst interval.
	const float offset = stage.evenDistribution ? 0.0f : Min( stage.delay[ 0 ], stage.delay[ 1 ] );
	const float start  = ( offset + ( stage.relativeBolt ? 1.0f : 0.0f ) ) * 0.001f;
	fx += va( "spawner \"%s%d\" { %s start %g,%g count %g,%g ", prefix, i,
			  stage.evenDistribution ? "ravenEvenBurst" : "ravenBurst", start, start, stage.count[ 0 ],
			  stage.count[ 1 ] );
	if ( interval > 0 ) {
		fx += va( "duration %g,%g ", interval, interval );
	}
	if ( outputNamespace.academy ) {
		fx += "ravenAcademyCount ";
	}
	RunnerCull( fx, stage );
	if ( stage.cheapOrigin ) {
		fx += "ravenWorldOffset ";
	}
	if ( stage.relativeBolt ) {
		fx += "ravenBolt locked ";
	} else if ( stage.bolted ) {
		fx += "ravenBolt ";
	}
	fx += RunnerMotionDomain( stage.absoluteVelocity, stage.absoluteAccel );
	if ( stage.sphere ) {
		fx += va( "%s ( %g %g %g %g ) ", stage.radial ? "ravenRadial" : "ravenSphere", stage.radius[ 0 ],
				  stage.radius[ 1 ], stage.height[ 0 ], stage.height[ 1 ] );
	} else if ( stage.cylinder ) {
		fx += va( "%s ( %g %g %g %g ) ", stage.radial ? "ravenCylinderRadial" : "ravenCylinderOrigin",
				  stage.radius[ 0 ], stage.radius[ 1 ], stage.height[ 0 ], stage.height[ 1 ] );
	}
}

static void RunnerLine( idStr &fx, const runnerStage_t &stage, int i, const idStr &material, bool trace,
						const idStr *alternates, bool multiplayer, bool endpoints = false, const char *child = NULL ) {
	RunnerBurst( fx, stage, "line", i );
	if ( endpoints ) {
		fx += stage.traceEnd ? "ravenTraceEnd " : "ravenEndpoint ";
		if ( child && RunnerTraceChild( stage.traceEnd, stage.traceImpact ) ) {
			fx += va( "effect \"%s\" ", child );
		}
	}
	fx += "locked\n";
	if ( stage.electricity ) {
		fx += va( "electricity { ravenStep 16 intensity %g,%g jitterRate 60 jitterSize 3,7,7 ", stage.intensity[ 0 ],
				  stage.intensity[ 1 ] );
		if ( stage.taper ) {
			fx += "taper ";
		}
		if ( stage.grow ) {
			fx += "grow ";
		}
		if ( stage.branch ) {
			fx += "branch ";
		}
	} else {
		fx += "line { ";
	}
	fx += va( "duration %g,%g %s material \"%s\"\n", stage.life[ 0 ] * 0.001f, stage.life[ 1 ] * 0.001f,
			  stage.alpha ? "" : "blend add", material.c_str( ) );
	for ( int j = 1; j < stage.refCount; ++j ) {
		fx += va( "ravenMaterial \"%s\"\n", alternates[ j - 1 ].c_str( ) );
	}
	RunnerSpriteMotion( fx, stage, multiplayer );
	fx += "start { ";
	RunnerVector( fx, "position", stage.origin );
	if ( endpoints && stage.traceEnd && !stage.traceOffset ) {
		fx += "length { point 0,0,0 } ";
	} else if ( trace ) {
		fx += "length { line 0,0,0,0,0,0 useEndOrigin } ";
	} else {
		RunnerVector( fx, "length", stage.origin2 );
	}
	fx += va( "size { box %g,%g } fade { box %g,%g } ", stage.size[ 0 ], stage.size[ 1 ], stage.fade[ 0 ],
			  stage.fade[ 1 ] );
	RunnerVector( fx, "tint", stage.tint );
	fx += "} motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\nend { ";
	fx += va( "size { box %g,%g } fade { box %g,%g } ", stage.sizeEnd[ 0 ], stage.sizeEnd[ 1 ], stage.fadeEnd[ 0 ],
			  stage.fadeEnd[ 1 ] );
	RunnerVector( fx, "tint", stage.tintEnd );
	fx += "} } }\n";
}

static void RunnerParticle( idStr &fx, const runnerStage_t &stage, int i, const idStr &material, bool multiplayer,
							const char *const *alternatives = NULL, bool oriented = false, const char *sheets = NULL,
							const char *impact = NULL ) {
	if ( stage.sound ) {
		RunnerSound( fx, stage, material );
		return;
	}
	if ( stage.light ) {
		fx += "light \"fire\" { ";
		RunnerCull( fx, stage );
		fx += va( "start %g,%g light { duration %g,%g material \"lights/defaultPointLight\" ravenClock\n",
				  stage.delay[ 0 ] * 0.001f, stage.delay[ 1 ] * 0.001f, stage.life[ 0 ] * 0.001f,
				  stage.life[ 1 ] * 0.001f );
		char text[ 96 ];
		stage.sizeCurve.Write( text, false, stage.size, stage.sizeEnd );
		fx += text;
		stage.rgbCurve.WriteRGB( text, stage.tint, stage.tintEnd );
		fx += text;
		if ( stage.pairedTint ) {
			fx += "ravenPairedTint\n";
		}
		fx += "start { ";
		char endpoint[ 384 ];
		WriteLightEndpoint( endpoint, stage.size[ 0 ], stage.size[ 1 ], stage.tint );
		fx += endpoint;
		RunnerVector( fx, "position", stage.origin );
		fx += "} motion { size { envelope linear } tint { envelope linear } }\nend { ";
		WriteLightEndpoint( endpoint, stage.sizeEnd[ 0 ], stage.sizeEnd[ 1 ], stage.tintEnd );
		fx += endpoint;
		fx += "} } }\n";
		return;
	}
	RunnerBurst( fx, stage, "stage", i );
	// FxScheduler applies gravity in world Z after rotating the authored acceleration.
	fx += oriented ? "\noriented { ravenQuad " : "\nsprite { ";
	fx += va( "duration %g,%g %s material \"%s\" ravenGravity %g,%g\n", stage.life[ 0 ] * 0.001f,
			  stage.life[ 1 ] * 0.001f, stage.alpha ? "" : "blend add", material.c_str( ), stage.gravity[ 0 ],
			  stage.gravity[ 1 ] );
	if ( sheets ) {
		fx += sheets;
	}
	for ( int j = 1; alternatives && j < stage.refCount; ++j ) {
		fx += va( "ravenMaterial \"%s\"\n", alternatives[ j - 1 ] );
	}
	RunnerSpriteMotion( fx, stage, multiplayer );
	if ( multiplayer && !oriented && !stage.rotationDelta[ 0 ] && !stage.rotationDelta[ 1 ] ) {
		fx += outputNamespace.academy ? "ravenRotationNear 4\n" : "ravenRotationNear 12\n";
	}
	RunnerImpactRule( fx, stage, multiplayer );
	RunnerImpact( fx, stage, impact );
	fx += "start { ";
	RunnerVector( fx, "position", stage.origin );
	RunnerVector( fx, "velocity", stage.velocity );
	RunnerVector( fx, "acceleration", stage.acceleration );
	if ( oriented ) {
		// The surface normal is local X. The texture's rotation is its roll.
		fx += va( "direction { point 1,0,0 } rotate { box 0,0,%g,0,0,%g } ", stage.rotation[ 0 ] / 360.0f,
				  stage.rotation[ 1 ] / 360.0f );
	} else {
		fx += va( "rotate { box %g,%g } ", stage.rotation[ 0 ] / 360.0f, stage.rotation[ 1 ] / 360.0f );
	}
	RunnerEnvelope( fx, stage.size, stage.tint, stage.fade );
	fx += "}\nmotion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\nend { ";
	RunnerEnvelope( fx, stage.sizeEnd, stage.tintEnd, stage.fadeEnd );
	fx += "} } }\n";
}

static bool ExportRunnerArcs( assetSet_t &assets, const idStr &root, const char *path, uint64_t &work, uint64_t &output,
							  idList<idStr> &owned ) {
	runnerStage_t stages[ 9 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, false, false, true, false,
						   false, false, false, true ) ) {
		return false;
	}
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	media.effects	   = "effect effects/" + root + "\n{\nsize 131072\n";
	idStr shader;
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.sound ) {
			// Kejim samples the sound independently of either green arc.
			if ( !RunnerAudio( assets, root, stage.refs, stage.refCount, false, stage.lessAttenuation, media.sounds,
							   work, output, owned ) ) {
				return false;
			}
			RunnerSound( media.effects, stage, root );
			continue;
		}
		if ( ( !stage.electricity && !stage.line ) || stage.refCount != 1 || ( stage.traceOffset && !stage.traceEnd ) ||
			 ( stage.electricity && stage.intensity[ 1 ] <= 0 ) ) {
			return false;
		}
		if ( shader.IsEmpty( ) ) {
			shader			  = stage.refs[ 0 ];
			const bool	bline = !shader.Icmp( "gfx/misc/bline" );
			const char *image = bline									? "gfx/misc/bline.tga"
								: !shader.Icmp( "gfx/misc/blueLine" )	? "gfx/misc/blueline.jpg"
								: !shader.Icmp( "gfx/misc/whiteLine2" ) ? "gfx/misc/whiteline2.jpg"
																		: NULL;
			if ( !image || !PanelImage( assets, root, "_line", image, bline ? "gl_one, gl_one_minus_src_alpha" : "add",
										"vertexColor", media.materials, work, output, owned ) ) {
				return false;
			}
		} else if ( shader.Icmp( stage.refs[ 0 ] ) ) {
			return false;
		}
		RunnerLine( media.effects, stage, i, root + "_line", false, NULL, false, true );
	}
	media.effects += "}\n";
	return !shader.IsEmpty( ) && media.Publish( true );
}

static bool ExportRunnerBeamTrail( assetSet_t &assets, const idStr &root, const char *path, uint64_t &work,
								   uint64_t &output, idList<idStr> &owned ) {
	runnerStage_t beam[ 3 ], lights[ 2 ], bolts[ 2 ];
	int			  count;
	const bool	  arcsEnabled = idStr::Icmp( path, "env/yavin_force" ) != 0;
	const char	 *lightGraph  = arcsEnabled ? "env/beam_lights" : "env/force_lights";
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", beam, count, work, true, false, true ) ||
		 count != 3 || !beam[ 2 ].pointEmitter || beam[ 2 ].refCount || !beam[ 2 ].physics ||
		 !beam[ 2 ].expensivePhysics || !beam[ 2 ].impactKills || beam[ 2 ].emitFx.Icmp( lightGraph ) ||
		 !ReadRunnerGraph( assets, "effects/" + beam[ 2 ].emitFx + ".efx", lights, count, work ) ||
		 count != ( arcsEnabled ? 2 : 1 ) || !lights[ 0 ].light ) {
		return false;
	}
	if ( arcsEnabled &&
		 ( !lights[ 1 ].play || lights[ 1 ].refCount != 1 || lights[ 1 ].refs[ 0 ].Icmp( "env/beam_bolts" ) ||
		   !RunnerSoundPulse( lights[ 1 ].count[ 0 ], lights[ 1 ].count[ 1 ] ) ||
		   !ReadRunnerGraph( assets, "effects/env/beam_bolts.efx", bolts, count, work, false, false, true, false, false,
							 false, false, true ) ||
		   count != 2 ) ) {
		return false;
	}
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	if ( !PanelImage( assets, root, "_line", "gfx/misc/whiteline2.jpg", "add", "vertexColor", media.materials, work,
					  output, owned ) ) {
		return false;
	}
	const idStr name	 = "effects/" + root;
	const idStr material = root + "_line";
	idStr	   &fx		 = media.effects;
	fx					 = "effect " + name + "\n{\nsize 131072\n";
	idStr arcs			 = "effect " + name + "_bolts\n{\nsize 131072\n";
	for ( int i = 0; i < 2; ++i ) {
		if ( !beam[ i ].line || !beam[ i ].traceEnd || beam[ i ].refCount != 1 ||
			 beam[ i ].refs[ 0 ].Icmp( "gfx/misc/whiteLine2" ) ||
			 ( arcsEnabled && ( !bolts[ i ].electricity || !bolts[ i ].traceEnd || !bolts[ i ].traceOffset ||
								bolts[ i ].refCount != 1 || bolts[ i ].refs[ 0 ].Icmp( beam[ i ].refs[ 0 ] ) ) ) ) {
			return false;
		}
		RunnerLine( fx, beam[ i ], i, material, false, NULL, false, true );
		if ( arcsEnabled ) {
			RunnerLine( arcs, bolts[ i ], i, material, false, NULL, false, true );
		}
	}
	arcs += "}\n";
	// FxRunner's admission is shared by the two bolts. The light is
	// unconditional, including when the optional child rolls zero.
	idStr trail = "effect " + name + "_lights\n{\nsize 300\n";
	RunnerParticle( trail, lights[ 0 ], 0, material, false );
	if ( arcsEnabled ) {
		const runnerStage_t &pulse = lights[ 1 ];
		trail += va( "effect \"bolts\" { ravenBurst count %g,%g start %g,%g effect \"%s_bolts\" }\n", pulse.count[ 0 ],
					 pulse.count[ 1 ], pulse.delay[ 0 ] * 0.001f, pulse.delay[ 1 ] * 0.001f, name.c_str( ) );
	}
	trail += "}\n";
	const runnerStage_t &emitter = beam[ 2 ];
	RunnerBurst( fx, emitter, "trail", 2 );
	fx += va( "model { duration %g,%g ravenPointEmitter %g,%g %g,%g \"%s_lights\"\n", emitter.life[ 0 ] * 0.001f,
			  emitter.life[ 1 ] * 0.001f, emitter.density[ 0 ], emitter.density[ 1 ], emitter.variance[ 0 ],
			  emitter.variance[ 1 ], name.c_str( ) );
	RunnerImpactRule( fx, emitter, false );
	RunnerImpact( fx, emitter );
	fx += "start { ";
	RunnerVector( fx, "velocity", emitter.velocity );
	fx += "} } }\n}\n";
	return ( !arcsEnabled || PublishSceneMedia( name + "_bolts.fx", arcs.c_str( ), arcs.Length( ), output, owned ) ) &&
		   PublishSceneMedia( name + "_lights.fx", trail.c_str( ), trail.Length( ), output, owned ) &&
		   media.Publish( true );
}

static bool ExportRunnerElectricity( assetSet_t &assets, const idStr &root, bool multiplayer, uint64_t &work,
									 uint64_t &output, idList<idStr> &owned ) {
	runnerStage_t stages[ 6 ];
	int			  count = 0;
	if ( !ReadRunnerGraph( assets, "effects/env/electricity.efx", stages, count, work ) || count != 2 ) {
		return false;
	}
	const runnerStage_t &bolt  = stages[ 0 ];
	const runnerStage_t &flash = stages[ 1 ];
	if ( !bolt.electricity || !bolt.traceEnd || bolt.refCount != 1 || bolt.refs[ 0 ].Icmp( "gfx/misc/blueLine" ) ||
		 bolt.count[ 0 ] != 1 || bolt.count[ 1 ] != 1 || bolt.intensity[ 1 ] <= 0 || flash.electricity || flash.sound ||
		 flash.light || flash.refCount != 1 || flash.refs[ 0 ].Icmp( "gfx/misc/lightningFlash" ) ) {
		return false;
	}
	idStr materials;
	if ( !PanelImage( assets, root, "_line", "gfx/misc/blueline.jpg", "add", "vertexColor", materials, work, output,
					  owned ) ||
		 !PanelImage( assets, root, "_flash", "gfx/misc/lightningflash.jpg", "add", "vertexColor", materials, work,
					  output, owned ) ) {
		return false;
	}
	idStr fx = "effect effects/" + root + "\n{\n";
	fx += multiplayer ? "size 16384\n" : "size 131072\n";
	RunnerBurst( fx, bolt, "bolt", 0 );
	fx += "locked\nelectricity { ";
	// SP resets the fork budget for each bolt. The MP renderer leaves
	// its file-static counter at zero, even when RF_FORKED is present.
	fx += multiplayer ? "ravenStep 20 " : "ravenStep 16 ";
	if ( bolt.branch && !multiplayer ) {
		fx += "branch ";
	}
	if ( bolt.grow ) {
		fx += "grow ";
	}
	if ( bolt.taper ) {
		fx += "taper ";
	}
	fx +=
		va( "intensity %g,%g jitterRate 60 jitterSize 3,7,7 duration %g,%g blend add material \"%s_line\"\n",
			bolt.intensity[ 0 ], bolt.intensity[ 1 ], bolt.life[ 0 ] * 0.001f, bolt.life[ 1 ] * 0.001f, root.c_str( ) );
	RunnerSpriteMotion( fx, bolt, multiplayer );
	fx += va( "start { size { line %g,%g } length { line 0,0,0,0,0,0 useEndOrigin } fade { box %g,%g } ",
			  bolt.size[ 0 ], bolt.size[ 1 ], bolt.fade[ 0 ], bolt.fade[ 1 ] );
	RunnerVector( fx, "tint", bolt.tint );
	fx += "} motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }\n";
	fx += va( "end { size { line %g,%g } fade { box %g,%g } ", bolt.sizeEnd[ 0 ], bolt.sizeEnd[ 1 ], bolt.fadeEnd[ 0 ],
			  bolt.fadeEnd[ 1 ] );
	RunnerVector( fx, "tint", bolt.tintEnd );
	fx += "}\n}\n}\n";
	RunnerParticle( fx, flash, 1, root + "_flash", multiplayer );
	fx += "}\n";
	return PublishSceneMedia( "materials/" + root + ".mtr", materials.c_str( ), materials.Length( ), output, owned ) &&
		   PublishSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), output, owned );
}

// Outcast smoke uses additive steam. Academy droid smoke instead supplies
// FX_USE_ALPHA and a shader alias whose source image lives under gfx/effects.
static bool RunnerSmokeImage( assetSet_t &assets, const runnerStage_t &stage, idStr &image, uint64_t &work,
							  int index = -1 ) {
	assetReference_t source;
	idList<byte>	 bytes;
	if ( ( index < 0 && stage.refCount != 1 ) || index >= stage.refCount || stage.light || stage.sound ||
		 !assets.Find( "shaders/effects.shader", source ) || !assets.Read( source, bytes, 1024u * 1024u ) ||
		 assets.Diagnostic( ).references > work ) {
		return false;
	}
	work -= assets.Diagnostic( ).references;
	shaderSettings_t settings;
	settings.limits.maximumReferences = work;
	shaderView_t shaders;
	char		 path[ 512 ];
	char		 normalized[ 512 ];
	if ( !shaders.Open( bytes.Ptr( ), bytes.Num( ), settings ) ||
		 !SimpleRunnerShader( shaders, stage.refs[ Max( 0, index ) ], stage.alpha, path, sizeof( path ) ) ||
		 !archiveView_t::Normalize( path, normalized ) || idStr::Icmpn( normalized, "gfx/", 4 ) ) {
		return false;
	}
	work -= shaders.Diagnostic( ).references;
	image = normalized;
	if ( !idStr::CheckExtension( normalized, ".tga" ) && !idStr::CheckExtension( normalized, ".jpg" ) ) {
		image += assets.Find( image + ".tga", source ) ? ".tga" : ".jpg";
	}
	return true;
}

// CFxScheduler chooses a sound handle when a primitive is due. Give the
// mixer one ordered sample list per stage, not one effect per combination.
static bool RunnerPulseAudio( flybyMedia_t &media, const runnerStage_t &stage, int i, bool multiplayer ) {
	return RunnerAudio( media.assets, media.root + va( "_s%d_0", i ), stage.refs, stage.refCount, multiplayer,
						stage.lessAttenuation, media.sounds, media.work, media.output, media.owned );
}

static void RotorPrimitive( idStr &fx, const runnerStage_t &stage, int i, const idStr &path, bool arena,
							const char *emitter, const char *const *alternatives );

static idStr RunnerSparkBinding( const runnerStage_t &call, bool academy );

static bool PublishRunnerParticles( flybyMedia_t &media, const runnerStage_t *stages, int count, bool multiplayer ) {
	const idStr &root = media.root;
	idStr		&fx	  = media.effects;
	fx += "effect effects/" + root + "\n{\nsize 256\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.play ) {
			// Each due call selects a complete child, not a combination of
			// that child's independently scheduled stages.
			const int segments = RunnerCallSegments( stage.count[ 0 ], stage.count[ 1 ], stage.evenDistribution );
			if ( !segments ) {
				return false;
			}
			for ( int birth = 0; birth < segments; ++birth ) {
				if ( stage.evenDistribution ) {
					const float delay = idMath::Floor( RunnerCallDelay( stage.delay[ 0 ], stage.delay[ 1 ], birth, segments ) ) * 0.001f;
					fx += va( "effect \"call%d_%d\" { ravenBurst count 1,1 start %g,%g ", i, birth, delay, delay );
				} else {
					fx += RunnerSparkBinding( stage, outputNamespace.academy );
				}
				RunnerCull( fx, stage );
				const float *o = stage.origin;
				if ( o[ 0 ] || o[ 1 ] || o[ 2 ] || o[ 3 ] || o[ 4 ] || o[ 5 ] ) {
					fx += va( "%sravenCallOrigin ( %g %g %g %g %g %g ) ", stage.cheapOrigin ? "ravenWorldOffset " : "",
							  o[ 0 ], o[ 1 ], o[ 2 ], o[ 3 ], o[ 4 ], o[ 5 ] );
				}
				for ( int j = 0; j < stage.refCount; ++j ) {
					fx += "effect \"effects/" + stage.refs[ j ] + "\" ";
				}
				fx += "}\n";
			}
			continue;
		}
		if ( stage.pointEmitter ) {
			idStr binding = va( "ravenPointEmitter %g,%g %g,%g \"effects/%s\"\n", stage.density[ 0 ],
								stage.density[ 1 ], stage.variance[ 0 ], stage.variance[ 1 ], stage.emitFx.c_str( ) );
			RunnerImpact( binding, stage );
			RotorPrimitive( fx, stage, i, "", multiplayer, binding, NULL );
			continue;
		}
		idStr		paths[ 4 ];
		const char *alternatives[ 3 ] = { };
		for ( int j = 0; j < ( stage.sound ? 1 : Max( 1, stage.refCount ) ); ++j ) {
			paths[ j ] = root + va( "_s%d_%d", i, j );
			if ( j ) {
				alternatives[ j - 1 ] = paths[ j ].c_str( );
			}
		}
		const idStr impact = stage.impactFx.IsEmpty( ) ? idStr( ) : "effects/" + stage.impactFx;
		RunnerParticle( fx, stage, i, paths[ 0 ], multiplayer, alternatives, false, NULL,
						impact.IsEmpty( ) ? NULL : impact.c_str( ) );
	}
	fx += "}\n";
	if ( media.materials.IsEmpty( ) ) {
		// Light and sound graphs have no material declaration.
		return ( media.sounds.IsEmpty( ) || PublishSceneMedia( RunnerSoundBank( root ), media.sounds.c_str( ),
															   media.sounds.Length( ), media.output, media.owned ) ) &&
			   PublishSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), media.output, media.owned );
	}
	return media.Publish( true );
}

struct simpleRunner_t {
	runnerStage_t stages[ 6 ];
	int			  count = 0;
	idStr		  member;
	idStr		  root;
	int			  calls = 1;
};

static bool PrepareSimpleRunner( assetSet_t &assets, const char *member, uint64_t &work, simpleRunner_t &graph,
								 bool allowTrail ) {
	if ( !ReadRunnerGraph<6, true>( assets, member, graph.stages, graph.count, work ) ) {
		return false;
	}
	for ( int i = 0; i < graph.count; ++i ) {
		runnerStage_t &stage = graph.stages[ i ];
		if ( stage.play ) {
			if ( stage.refCount > 2 || !RunnerCallSegments( stage.count[ 0 ], stage.count[ 1 ], stage.evenDistribution ) ) {
				return false;
			}
			continue;
		}
		if ( stage.pointEmitter ) {
			if ( !allowTrail || !stage.emits || stage.refCount || !stage.impactFx.IsEmpty( ) ||
				 !stage.deathFx.IsEmpty( ) || stage.emitFx.IsEmpty( ) ) {
				return false;
			}
			continue;
		}
		if ( stage.light && ( stage.count[ 0 ] != 1 || stage.count[ 1 ] != 1 ) ) {
			return false;
		}
		for ( int j = 0; j < stage.refCount; ++j ) {
			assetReference_t source;
			idStr			&ref = stage.refs[ j ];
			if ( stage.sound ) {
				if ( !ResolveIcarusSound( assets, ref, source ) ) {
					return false;
				}
			} else {
				if ( !assets.Image( ref, source ) ) {
					idStr image;
					if ( !RunnerSmokeImage( assets, stage, image, work, j ) || !assets.Find( image, source ) ) {
						return false;
					}
				}
				if ( source.builtin ||
					 ( !idStr::CheckExtension( source.name, ".jpg" ) && !idStr::CheckExtension( source.name, ".tga" ) &&
					   !idStr::CheckExtension( source.name, ".png" ) ) ) {
					return false;
				}
				ref = source.name;
			}
		}
	}
	return true;
}

static bool PublishSimpleRunner( flybyMedia_t &media, const simpleRunner_t &graph, bool multiplayer ) {
	const runnerStage_t *stages = graph.stages;
	const int			 count	= graph.count;
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.play ) {
			continue;
		}
		if ( stage.sound ) {
			if ( !RunnerPulseAudio( media, stage, i, multiplayer ) ) {
				return false;
			}
			continue;
		}
		for ( int j = 0; j < stage.refCount; ++j ) {
			const idStr suffix = va( "_s%d_%d", i, j );
			if ( !media.Image( suffix, stage.refs[ j ], stage.alpha ) ) {
				return false;
			}
		}
	}
	return PublishRunnerParticles( media, stages, count, multiplayer );
}

// RegisterEffect resolves child references while reading the parent. Walk
// the reachable files before publishing, keeping completed children in
// dependency order. A cycle or unsupported child rejects the whole root.
struct simpleRunnerGraph_t {
	idList<simpleRunner_t> nodes;
	const char			  *ancestors[ 6 ];

	int Prepare( assetSet_t &assets, const char *member, const idStr &root, uint64_t &work, int depth ) {
		if ( depth >= 6 ) {
			return -1;
		}
		for ( int i = 0; i < depth; ++i ) {
			if ( !idStr::Icmp( member, ancestors[ i ] ) ) {
				return -1;
			}
		}
		for ( int i = 0; i < nodes.Num( ); ++i ) {
			if ( !nodes[ i ].member.Icmp( member ) ) {
				return i;
			}
		}
		ancestors[ depth ] = member;
		simpleRunner_t graph;
		if ( !PrepareSimpleRunner( assets, member, work, graph, depth == 0 ) ) {
			return -1;
		}
		graph.root	 = root;
		graph.member = member;
		for ( int i = 0; i < graph.count; ++i ) {
			runnerStage_t &stage = graph.stages[ i ];
			if ( !stage.pointEmitter && !stage.play && stage.impactFx.IsEmpty( ) ) {
				continue;
			}
			int		  cost		   = 0;
			const int alternatives = stage.play ? stage.refCount : 1;
			for ( int j = 0; j < alternatives; ++j ) {
				idStr &ref	 = stage.play ? stage.refs[ j ] : stage.pointEmitter ? stage.emitFx : stage.impactFx;
				idStr  child = ref.Icmpn( "effects/", 8 ) ? "effects/" + ref : ref;
				if ( !child.CheckExtension( ".efx" ) ) {
					child += ".efx";
				}
				char path[ 512 ];
				if ( !archiveView_t::Normalize( child, path ) ) {
					return -1;
				}
				const idStr name  = root + ( stage.play ? va( "_call%d_%d", i, j ) : stage.pointEmitter ? va( "_trail%d", i ) : va( "_impact%d", i ) );
				const int	index = Prepare( assets, path, name, work, depth + 1 );
				if ( index < 0 ) {
					return -1;
				}
				ref	 = nodes[ index ].root;
				cost = Max( cost, nodes[ index ].calls );
			}
			// Bound simultaneous child bursts independently of file reuse.
			// Each impact or scheduled birth can independently select the most costly branch.
			const float maximum = Max( stage.count[ 0 ], stage.count[ 1 ] );
			graph.calls += cost * ( stage.pointEmitter ? 1 : Max( 1, int( idMath::Ceil( maximum ) ) ) );
			if ( graph.calls > 64 ) {
				return -1;
			}
		}
		return nodes.Num( ) < 32 ? nodes.Append( graph ) : -1;
	}
};

// SP_fx_runner and the arena equivalent register fxFile by name. Optional
// unsupported effects retain their target and damage behavior without media.
static bool ExportSimpleRunner( assetSet_t &assets, const idStr &root, const char *member, bool multiplayer,
								uint64_t &work, uint64_t &output, idList<idStr> &owned, int &choices ) {
	choices = 0;
	simpleRunnerGraph_t graph;
	if ( graph.Prepare( assets, member, root, work, 0 ) < 0 ) {
		return true;
	}
	for ( int i = 0; i < graph.nodes.Num( ); ++i ) {
		const simpleRunner_t &node	= graph.nodes[ i ];
		flybyMedia_t		  media = { assets, work, output, owned, node.root, "", "", "" };
		if ( !PublishSimpleRunner( media, node, multiplayer ) ) {
			return false;
		}
	}
	choices = 1;
	return true;
}

static bool ExportRunnerParticles( assetSet_t &assets, const idStr &root, const char *member, int &choices,
								   uint64_t &work, uint64_t &output, idList<idStr> &owned, bool smoke,
								   bool multiplayer ) {
	flybyMedia_t  media = { assets, work, output, owned, root, "", "", "" };
	runnerStage_t stages[ 6 ];
	int			  count	 = 0;
	const bool	  impact = !idStr::Icmp( member, "effects/env/impact_dust.efx" );
	if ( !ReadRunnerGraph( assets, member, stages, count, work, impact, false, impact ) ||
		 ( smoke && ( count != 1 || stages[ 0 ].refCount != 1 || stages[ 0 ].light || stages[ 0 ].sound ) ) ) {
		return false;
	}
	choices = 1;
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( impact && ( !stage.cylinder || !stage.radial || stage.sphere || stage.refCount != 1 || stage.sound ||
						 stage.line || stage.model || stage.tail || stage.light || stage.shake ) ) {
			return false;
		}
		if ( stage.light ) {
			continue;
		}
		if ( stage.sound ) {
			for ( int j = 0; j < stage.refCount; ++j ) {
				if ( stage.refs[ j ].Icmp( "sound/effects/fallingrocks.mp3" ) ) {
					return false;
				}
			}
			if ( !RunnerPulseAudio( media, stage, i, multiplayer ) ) {
				return false;
			}
			continue;
		}
		for ( int j = 0; j < stage.refCount; ++j ) {
			const idStr		 suffix = va( "_s%d_%d", i, j );
			const idStr		&ref	= stage.refs[ j ];
			assetReference_t source;
			idStr			 image;
			// black_smoke2 mixes two direct alpha sheets with a third
			// shader that names its texture in a different directory.
			if ( smoke || !ref.Icmp( "gfx/misc/black_smoke2" ) ) {
				if ( !RunnerSmokeImage( assets, stage, image, work, j ) ) {
					return false;
				}
			} else {
				image = ref + ( assets.Find( ref + ".jpg", source ) ? ".jpg" : ".tga" );
			}
			if ( !media.Image( suffix, image, stage.alpha ) ) {
				return false;
			}
		}
	}
	return PublishRunnerParticles( media, stages, count, multiplayer );
}
