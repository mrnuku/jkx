// Copyright (C) 2026 JKX
// The droid and Wedge bursts pick one of two additive image sequences at
// birth. The original one-shot shaders run the rocket sequence at different
// speeds, then both passes terminate in black.
static bool RunnerExplosionSheets( flybyMedia_t &media, int rocketRate, idStr &sheets, bool rocketFirst = false,
								   bool rocketOnly = false ) {
	// tripMine/explosion names only rocket_explosion. The two shader
	// passes sample adjacent images of a single one-shot animation.
	sheets = rocketOnly ? va( "ravenSheet 7 %d\n", rocketRate )
						: va( "ravenSheets 7 %d %d\n", rocketFirst ? rocketRate : 7, rocketFirst ? 7 : rocketRate );
	for ( int i = 0; i < ( rocketOnly ? 7 : 14 ); ++i ) {
		const idStr suffix = va( "_frame%d", i );
		const idStr member =
			va( "gfx/exp/%s_%d.jpg", RunnerRocketSheet( i, rocketFirst || rocketOnly ) ? "rocket" : "exp1", i % 7 + 1 );
		if ( !media.Image( suffix, member ) ) {
			return false;
		}
		if ( i ) {
			sheets += "ravenMaterial \"" + media.root + suffix + "\"\n";
		}
	}
	return true;
}

static bool RunnerBurnMark( flybyMedia_t &media, const runnerStage_t &stage, bool bound = false ) {
	if ( stage.refCount < 1 || stage.refCount > 2 ) {
		return false;
	}
	idStr &fx = media.effects;
	fx += "decal \"mark\" { ravenBurst ";
	RunnerCull( fx, stage );
	fx += va( "count %g,%g decal { ", stage.count[ 0 ], stage.count[ 1 ] );
	for ( int j = 0; j < stage.refCount; ++j ) {
		// In both games burnmark4 samples burnmark3. Each projected
		// mark independently selects one of the authored materials.
		const idStr &ref	= stage.refs[ j ];
		const idStr	 suffix = j ? "_mark2" : "_mark";
		const char	*image	= !ref.Icmp( "gfx/damage/burnmark4" )	? "gfx/damage/burnmark3.tga"
							  : !ref.Icmp( "gfx/damage/burnmark1" ) ? "gfx/damage/burnmark1.tga"
																	: NULL;
		if ( !image || ( !bound && !media.Image( suffix, image, true ) ) ) {
			return false;
		}
		fx += va( "%s \"%s%s\" ", j ? "ravenMaterial" : "material", media.root.c_str( ), suffix.c_str( ) );
	}
	fx += va( "start { rotate { box %g,%g } ", stage.rotation[ 0 ] / 360.0f, stage.rotation[ 1 ] / 360.0f );
	RunnerEnvelope( fx, stage.size, stage.tint, stage.fade );
	fx += "} } }\n";
	return true;
}

static bool RunnerExplosionSound( flybyMedia_t &media, const runnerStage_t &stage, int i, bool multiplayer,
								  const char *prefix = "" ) {
	const int voices = RunnerSoundVoices( stage.count[ 0 ], stage.count[ 1 ] );
	if ( !voices ) {
		return false;
	}
	// Outcast's huge explosion plays two simultaneous CHAN_AUTO samples.
	// Give each its own shader and channel without duplicating the audio.
	for ( int j = 0; j < voices; ++j ) {
		const idStr shader = media.root + prefix + va( "_cue%d%s", i, j ? "_second" : "" );
		if ( !RunnerAudio( media.assets, shader, stage.refs, stage.refCount, multiplayer, stage.lessAttenuation,
						   media.sounds, media.work, media.output, media.owned ) ) {
			return false;
		}
		RunnerSound( media.effects, stage, shader, j, voices );
	}
	return true;
}

static bool RunnerProbeLegs( const char *base, flybyMedia_t &media, const runnerStage_t &stage, int i,
							 bool multiplayer ) {
	if ( stage.refCount != 2 || !stage.physics ||
		 stage.refs[ 0 ].Icmp( "models/players/droids/probe_droid_bigleg.md3" ) ||
		 stage.refs[ 1 ].Icmp( "models/players/droids/probe_droid_smleg.md3" ) ) {
		return false;
	}
	for ( int j = 0; j < stage.refCount; ++j ) {
		if ( !ExportStaticMd3( base, stage.refs[ j ], NULL, &media.owned, NULL, NULL, true ) ) {
			return false;
		}
	}
	RotorPrimitive( media.effects, stage, i, stage.refs[ 0 ], multiplayer );
	return true;
}

static bool RunnerWedgeRing( flybyMedia_t &media, const runnerStage_t &stage, int i ) {
	const idStr material = media.root + "_shockwave";
	const idStr model	 = "models/" + material + ".lwo";
	// Both radii use the same linear/nonlinear breakpoint but the first
	// shockwave stretches along the blast axis while the second stays flat.
	if ( stage.refCount != 1 || stage.refs[ 0 ].Icmp( "gfx/misc/shockwave" ) ||
		 stage.alphaCurve.flags != runnerCurve_t::LINEAR ||
		 stage.sizeCurve.flags != ( runnerCurve_t::LINEAR | runnerCurve_t::NONLINEAR ) ||
		 stage.nearCurve.flags != stage.sizeCurve.flags ||
		 stage.lengthCurve.flags != ( i == 11 ? runnerCurve_t::LINEAR : 0 ) ||
		 stage.sizeCurve.parm[ 0 ] != stage.sizeCurve.parm[ 1 ] ||
		 stage.nearCurve.parm[ 0 ] != stage.sizeCurve.parm[ 0 ] ||
		 stage.nearCurve.parm[ 1 ] != stage.sizeCurve.parm[ 1 ] ) {
		return false;
	}
	if ( i == 11 ) {
		idStr image = "textures/" + material + ".jpg";
		if ( !BindSceneImage( media.assets, "gfx/misc/shockwave.jpg", image, media.work, media.output, media.owned ) ||
			 !RunnerRing( model, material, 1, 1, media.work, media.output, media.owned ) ) {
			return false;
		}
		media.materials += material + "\n{\nnoShadows\ntwoSided\ntranslucent\n{\nblend add\nmap " + image +
						   "\nvertexColor\nscale 2, 1\n}\n}\n";
	}
	idStr &fx = media.effects;
	RunnerBurst( fx, stage, "ring", i );
	fx += va( "\nmodel { duration %g,%g blend add ravenCylinder ( 1 1 16 ) material \"%s\" model \"%s\"\n",
			  stage.life[ 0 ] * .001f, stage.life[ 1 ] * .001f, material.c_str( ), model.c_str( ) );
	char directive[ 96 ];
	stage.sizeCurve.WriteDirective( directive, "ravenSizeCurve", false );
	fx += directive;
	fx += va( "ravenLengthCurve %d 0 0\nstart { ", stage.lengthCurve.flags );
	RunnerVector( fx, "position", stage.origin );
	fx += va( "size { box %g,%g,%g,%g,%g,%g } fade { box %g,%g } }\n", stage.length[ 0 ], stage.size[ 0 ],
			  stage.nearRadius[ 0 ], stage.length[ 1 ], stage.size[ 1 ], stage.nearRadius[ 1 ], stage.fade[ 0 ],
			  stage.fade[ 1 ] );
	fx += "motion { size { envelope linear } fade { envelope linear } }\n";
	fx += va( "end { size { box %g,%g,%g,%g,%g,%g } fade { box %g,%g } } } }\n", stage.lengthEnd[ 0 ],
			  stage.sizeEnd[ 0 ], stage.nearEnd[ 0 ], stage.lengthEnd[ 1 ], stage.sizeEnd[ 1 ], stage.nearEnd[ 1 ],
			  stage.fadeEnd[ 0 ], stage.fadeEnd[ 1 ] );
	return true;
}

static bool RunnerExplosionParticle( flybyMedia_t &media, const runnerStage_t &stage, int i, idDict &images,
									 bool multiplayer, const char *prefix, const char *impact = NULL ) {
	idStr	   &fx = media.effects;
	idStr		material[ 4 ];
	const char *alternates[ 3 ] = { };
	if ( stage.refCount > 4 ) {
		return false;
	}
	for ( int j = 0; j < stage.refCount; ++j ) {
		const idStr &ref = stage.refs[ j ];
		material[ j ]	 = images.GetString( ref );
		if ( material[ j ].IsEmpty( ) ) {
			const idStr suffix = va( "%s_s%d_%d", prefix, i, j );
			// steam_jet's snowpuff2 is additive despite its TGA source.
			assetReference_t source;
			idStr			 member;
			if ( !ref.Icmp( "effects/fire" ) || !ref.Icmp( "gfx/misc/black_smoke" ) ||
				 !ref.Icmp( "gfx/misc/black_smoke2" ) ) {
				if ( !RunnerSmokeImage( media.assets, stage, member, media.work, j ) ) {
					return false;
				}
			} else if ( !ref.Icmp( "gfx/effects/rorangeShot" ) ) {
				member = "gfx/effects/rorange_shot.tga";
			} else if ( !ref.Icmp( "wake" ) ) {
				member = "gfx/misc/splash.jpg";
			} else if ( !ref.Icmp( "sun2" ) ) {
				member = "gfx/misc/sun.jpg";
			} else if ( !ref.Icmp( "gfx/chunks/chain1" ) || !ref.Icmp( "gfx/chunks/chain2" ) ) {
				member = ref + ".png";
			} else if ( !ref.Icmp( "gfx/misc/fxflare" ) ) {
				member = "gfx/misc/flare.jpg";
			} else if ( !ref.Icmp( "gfx/effects/wcloud.tga" ) ) {
				// takeoff spells the extension explicitly. R_LoadImage retries
				// the extensionless name using the other image loaders.
				member = media.assets.Find( ref, source ) ? ref : idStr( "gfx/effects/wcloud.jpg" );
			} else if ( !ref.Icmpn( "gfx/", 4 ) ) {
				member = ref + ( stage.alpha || !media.assets.Find( ref + ".jpg", source ) ? ".tga" : ".jpg" );
			}
			// gfx2.shader uses source alpha for the bubble image even in
			// water_splash's mixed bubble and white flare particle.
			if ( member.IsEmpty( ) ||
				 !media.Image( suffix, member, stage.alpha || !ref.Icmp( "gfx/effects/bubble" ) ) ) {
				return false;
			}
			material[ j ] = media.root + suffix;
			images.Set( ref, material[ j ] );
		}
		if ( j ) {
			alternates[ j - 1 ] = material[ j ].c_str( );
		}
	}
	if ( stage.line ) {
		RunnerLine( fx, stage, i, material[ 0 ], false, material + 1, multiplayer );
	} else if ( stage.tail || stage.shake ) {
		// ParseElasticity accepts bounce/intensity without enabling physics.
		idStr binding;
		if ( impact ) {
			RunnerImpact( binding, stage, impact );
		}
		RotorPrimitive( fx, stage, i, material[ 0 ], multiplayer, impact ? binding.c_str( ) : NULL, alternates );
	} else {
		RunnerParticle( fx, stage, i, material[ 0 ], multiplayer, alternates, stage.oriented, NULL, impact );
	}
	return true;
}

static bool ExportRunnerSplash( assetSet_t &assets, const idStr &root, const char *path, uint64_t &work,
								uint64_t &output, idList<idStr> &owned ) {
	const bool	  thrust  = !idStr::Icmp( path, "env/thruster" );
	const bool	  slime	  = !idStr::Icmp( path, "env/slime_pour" );
	const bool	  drip	  = !idStr::Icmp( path, "doom/drip" );
	const bool	  spray	  = !idStr::Icmp( path, "env/waterspray" );
	const bool	  steam	  = spray || !idStr::Icmp( path, "env/water_drops_steam" );
	const int	  impact  = spray ? 3 : 0;
	const int	  parents = spray ? 6 : drip || steam ? 2 : 1;
	const bool	  tail	  = drip || steam;
	const char	 *child	  = drip	 ? "doom/dripsplash"
							: spray	 ? "env/water_steam3"
							: steam	 ? "env/water_steam2"
							: thrust ? "env/thruster_spray"
							: slime	 ? "env/slime_splash"
									 : "env/water_splash";
	runnerStage_t source[ 6 ], splash[ 4 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", source, count, work, true, false, true, false,
						   false, false, false, false, NULL, child, impact ) ||
		 count != parents || source[ impact ].tail != tail || !source[ impact ].physics ||
		 !source[ impact ].impactKills || source[ impact ].line || source[ impact ].model ||
		 ( tail && !spray &&
		   ( source[ 1 ].tail != steam || source[ 1 ].physics != steam || source[ 1 ].impactKills != steam ) ) ||
		 !ReadRunnerGraph( assets, "effects/" + source[ impact ].impactFx + ".efx", splash, count, work, tail, false,
						   true, false, true ) ||
		 count != ( drip	 ? 3
					: steam	 ? 2
					: thrust ? 1
					: slime	 ? 2
							 : 4 ) ) {
		return false;
	}
	// CParticle::UpdateOrigin plays the child on contact, before killing the
	// parent. A timed death or a surface with SURF_NOIMPACT has no splash.
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	const idStr	 name  = "effects/" + root;
	const idStr	 hit   = name + "_impact";
	idDict		 images;
	media.effects = "effect " + hit + "\n{\nsize 512\n";
	for ( int i = 0; i < count; ++i ) {
		runnerStage_t &stage = splash[ i ];
		if ( stage.light || stage.line || stage.sphere || stage.model || stage.shake ||
			 ( tail ? !RunnerDripShape( steam, i, stage.sound, stage.tail, stage.oriented, stage.physics )
					: stage.sound || !RunnerSplashShape( count, i, stage.oriented, stage.cylinder, stage.radial ) ) ) {
			return false;
		}
		if ( stage.absoluteVelocity && !stage.absoluteAccel ) {
			// Steam rises along world Z, independent of the surface normal.
			if ( !RunnerWorldVelocity( false, stage.acceleration ) ) {
				return false;
			}
			stage.absoluteAccel = true;
		}
		if ( stage.sound ? !RunnerExplosionSound( media, stage, i, false )
						 : !RunnerExplosionParticle( media, stage, i, images, false, "_impact" ) ) {
			return false;
		}
	}
	media.effects += "}\neffect " + name + "\n{\nsize 2048\n";
	// Only the first tail owns the callback. Academy's second shower
	// still dies on contact but creates no additional steam.
	for ( int i = 0; i < parents; ++i ) {
		const runnerStage_t &stage = source[ i ];
		if ( stage.light || stage.line || stage.model || stage.sound || stage.shake ||
			 ( spray && !RunnerWaterSprayStage( i, stage.tail, stage.physics, stage.impactKills ) ) ||
			 !RunnerExplosionParticle( media, stage, i, images, false, "", i == impact ? hit.c_str( ) : NULL ) ) {
			return false;
		}
	}
	media.effects += "}\n";
	return media.Publish( true );
}

// The same twelve primitives ship at different paths. Preserve the authored
// counts and delays per primitive, and choose each spark or chunk at birth.
static bool FighterExplosion( flybyMedia_t &media, const char *base, bool breakSound, const char *suffix ) {
	const char *member =
		outputNamespace.academy ? "effects/explosions/fighter_explosion2.efx" : "effects/fighter_explosion2.efx";
	runnerStage_t stages[ 12 ];
	int			  count;
	if ( !ReadRunnerGraph( media.assets, member, stages, count, media.work, true, false, true, false, false, true ) ||
		 count != 12 || ( breakSound && !media.Audio( "_explode", "sound/weapons/tie_fighter/tieexplode.wav" ) ) ) {
		return false;
	}
	idDict images;
	media.effects = "effect effects/" + media.root + suffix + "\n{\nsize 1600\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.sound != ( i == 3 ) || stage.tail != ( i == 4 || i == 5 ) || stage.model != ( i == 7 ) ||
			 stage.decal != ( i == 11 ) || stage.light || stage.line || stage.shake ) {
			return false;
		}
		if ( stage.sound ) {
			// The graph's AT-ST crash uses CHAN_LESS_ATTEN, independently
			// of the breakable's explicit TIEexplode sample.
			if ( !RunnerExplosionSound( media, stage, i, false ) ) {
				return false;
			}
		} else if ( stage.model ) {
			if ( !RunnerProbeLegs( base, media, stage, i, false ) ) {
				return false;
			}
		} else if ( stage.decal ) {
			if ( !RunnerBurnMark( media, stage ) ) {
				return false;
			}
		} else if ( !RunnerExplosionParticle( media, stage, i, images, false, "" ) ) {
			return false;
		}
	}
	media.effects += "}\n";
	return true;
}

static bool FlybyExplosion( flybyMedia_t &media, const char *base, bool breakSound ) {
	return FighterExplosion( media, base, breakSound, "_break" );
}

static bool ExportMovingRunner( const char *base, assetSet_t &assets, const idStr &root, const char *path,
								uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	flybyMedia_t  media = { assets, work, output, owned, root, "", "", "" };
	const bool	  rock	= outputNamespace.academy;
	const idStr	  name	= "effects/" + root;
	runnerStage_t stages[ 3 ], child[ 3 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, true, false, true ) ||
		 count != ( rock ? 3 : 1 ) || !stages[ 0 ].model || !stages[ 0 ].physics || !stages[ 0 ].impactKills ||
		 stages[ 0 ].impactFx.Icmp( rock ? "env/rock_smash" : "fighter_explosion2" ) ||
		 stages[ 0 ].refCount != ( rock ? 3 : 1 ) ) {
		return false;
	}
	const runnerStage_t &first = stages[ 0 ];
	if ( rock ) {
		if ( !stages[ 1 ].model || !stages[ 1 ].physics || stages[ 1 ].impactKills || stages[ 1 ].refCount != 3 ||
			 !stages[ 2 ].sound || !first.cheapOrigin || !stages[ 1 ].cheapOrigin ) {
			return false;
		}
	} else if ( !first.emits || first.emitFx.Icmp( "env/tie_fire" ) || !FlybyExplosion( media, base, false ) ) {
		return false;
	}
	for ( int i = 0; i < first.refCount; ++i ) {
		if ( ( rock && first.refs[ i ].Icmp( stages[ 1 ].refs[ i ] ) ) ||
			 !ExportStaticMd3( base, first.refs[ i ], NULL, &owned, NULL, NULL, true ) ) {
			return false;
		}
	}
	const idStr &graph = rock ? first.impactFx : first.emitFx;
	if ( !ReadRunnerGraph( assets, "effects/" + graph + ".efx", child, count, work, true, false, true ) || count != 3 ||
		 child[ 0 ].sound != rock || child[ 1 ].tail == rock ) {
		return false;
	}
	idDict images;
	media.effects += "effect " + name + ( rock ? "_break" : "_trail" ) + "\n{\nsize 1024\n";
	for ( int i = 0; i < count; ++i ) {
		// The rock chips specify absoluteVel with zero authored acceleration.
		// Gravity remains a separate world-Z term in either frame.
		if ( child[ i ].absoluteVelocity && !child[ i ].absoluteAccel ) {
			if ( !RunnerWorldVelocity( false, child[ i ].acceleration ) ) {
				return false;
			}
			child[ i ].absoluteAccel = true;
		}
		if ( child[ i ].sound ? !RunnerExplosionSound( media, child[ i ], i, false )
							  : !RunnerExplosionParticle( media, child[ i ], i, images, false, "_child" ) ) {
			return false;
		}
	}
	media.effects += "}\neffect " + name + va( "\n{\nsize %g\n", rock ? 2048.0f : 16384.0f );
	idStr binding;
	if ( !rock ) {
		const float half = first.maxs[ 0 ];
		if ( !RunnerTraceCube( first.mins, first.maxs ) ) {
			return false;
		}
		binding = va( "ravenModelSurfaces ravenEmitter %g %g,%g %g,%g \"%s_trail\"\n", half, first.density[ 0 ],
					  first.density[ 1 ], first.variance[ 0 ], first.variance[ 1 ], name.c_str( ) );
	}
	binding += "impact { remove 1 effect \"" + name + "_break\" }\n";
	RotorPrimitive( media.effects, first, 0, first.refs[ 0 ], false, binding );
	if ( rock ) {
		// Only the first burst shatters. The second continues after impact.
		RotorPrimitive( media.effects, stages[ 1 ], 1, stages[ 1 ].refs[ 0 ], false );
		if ( !RunnerExplosionSound( media, stages[ 2 ], 2, false ) ) {
			return false;
		}
	}
	media.effects += "}\n";
	return media.Publish( true );
}

static bool BomberExplosion( flybyMedia_t &media, const char *suffix );

static bool BomberEffects( flybyMedia_t &media, int &repeatDelay ) {
	runnerStage_t falling[ 2 ];
	int			  count;
	if ( !ReadRunnerGraph( media.assets, "effects/ships/tiebomber_bomb_falling.efx", falling, count, media.work, false,
						   false, false, false, false, false, false, false, &repeatDelay ) ||
		 count != 2 || !repeatDelay || !media.Image( "_sun", "gfx/misc/sun.jpg" ) ) {
		return false;
	}
	const idStr &root = media.root;
	idStr		&fx	  = media.effects;
	fx += "effect effects/" + root + "_falling\n{\nsize 256\n";
	for ( int i = 0; i < 2; ++i ) {
		runnerStage_t &stage = falling[ i ];
		if ( stage.light || stage.sound || stage.refCount != 1 || stage.refs[ 0 ].Icmp( "sun2" ) ) {
			return false;
		}
		// TieBomberThink requests a relative root. Both the core and the
		// spreading particles keep following the carrier after admission.
		stage.relativeBolt = true;
		RunnerParticle( fx, stage, i, root + "_sun", false );
	}
	fx += "}\n";
	return BomberExplosion( media, "_bomb" );
}

static bool BomberExplosion( flybyMedia_t &media, const char *suffix ) {
	runnerStage_t stages[ 7 ];
	int			  count;
	if ( !ReadRunnerGraph( media.assets, "effects/ships/tiebomber_explosion2.efx", stages, count, media.work, true,
						   false, false, false, true, false, true ) ||
		 count != 7 ) {
		return false;
	}
	idStr &fx = media.effects;
	idDict images;
	fx += "effect effects/" + media.root + suffix + "\n{\nsize 720\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.oriented != ( i == 2 ) || stage.shake != ( i == 5 ) || stage.sound != ( i == 6 ) || stage.model ||
			 stage.tail || stage.light ) {
			return false;
		}
		// The oriented ring and the two concussion samples are separate
		// even distributions. Neither fires the last birth at the endpoint.
		if ( stage.sound ? !RunnerExplosionSound( media, stage, i, false )
						 : !RunnerExplosionParticle( media, stage, i, images, false, "_bomb" ) ) {
			return false;
		}
	}
	fx += "}\n";
	return true;
}

// The large blast and ion cannon share the same one-shot rocket sheets
// and projected mark. Each graph still owns its particle and sound clocks.
struct blastBank_t {
	idDict images;
	idStr  sheets;
	bool   mark = false;
};

static bool RunnerBlast( flybyMedia_t &media, blastBank_t &bank, const char *path, const char *suffix,
						 bool multiplayer ) {
	const bool	  ion		 = !idStr::Icmp( path, "env/ion_cannon_explosion" );
	const bool	  smallBlast = !idStr::Icmp( path, "explosion1" );
	runnerStage_t stages[ 9 ];
	int			  count;
	if ( !ReadRunnerGraph( media.assets, idStr( "effects/" ) + path + ".efx", stages, count, media.work, true, false,
						   true, false, false, !smallBlast, !smallBlast && !ion ) ||
		 count != ( smallBlast ? 6 : 9 ) ) {
		return false;
	}
	idStr &fx = media.effects;
	fx		  = "effect effects/" + media.root + suffix + ( smallBlast ? "\n{\nsize 512\n" : "\n{\nsize 2048\n" );
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.tail || stage.line || stage.model ||
			 !RunnerBlastStage( smallBlast, ion, i, stage.light, stage.shake, stage.sound, stage.decal ) ) {
			return false;
		}
		if ( !smallBlast && ( i == 0 || i == 8 ) ) {
			if ( !stage.shaderTime || stage.refCount != 2 || stage.refs[ 0 ].Icmp( "gfx/exp/rocket_explosion" ) ||
				 stage.refs[ 1 ].Icmp( "gfx/exp/explosion1" ) ||
				 ( bank.sheets.IsEmpty( ) && !RunnerExplosionSheets( media, 6, bank.sheets, true ) ) ) {
				return false;
			}
			RunnerParticle( fx, stage, i, media.root + "_frame0", multiplayer, NULL, false, bank.sheets );
		} else if ( stage.decal ) {
			if ( stage.refCount != 1 || stage.refs[ 0 ].Icmp( "gfx/damage/burnmark4" ) ||
				 !RunnerBurnMark( media, stage, bank.mark ) ) {
				return false;
			}
			bank.mark = true;
		} else if ( stage.sound ) {
			if ( !RunnerExplosionSound( media, stage, i, multiplayer, suffix ) ) {
				return false;
			}
		} else if ( !RunnerExplosionParticle( media, stage, i, bank.images, multiplayer, suffix ) ) {
			return false;
		}
	}
	fx += "}\n";
	return true;
}

static bool IonExplosionEffect( assetSet_t &assets, const idStr &root, idStr &sounds, idStr &materials, uint64_t &work,
								uint64_t &output, idList<idStr> &owned, bool multiplayer ) {
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	blastBank_t	 bank;
	if ( !RunnerBlast( media, bank, "env/ion_cannon_explosion", "_explode", multiplayer ) ||
		 !PublishSceneMedia( "effects/" + root + "_explode.fx", media.effects.c_str( ), media.effects.Length( ), output,
							 owned ) ) {
		return false;
	}
	sounds += media.sounds;
	materials += media.materials;
	return true;
}

static bool ExportRunnerMine( flybyMedia_t &media, const char *path, bool multiplayer ) {
	runnerStage_t stages[ 9 ];
	int			  count;
	if ( !ReadRunnerGraph( media.assets, idStr( "effects/" ) + path + ".efx", stages, count, media.work, true, false,
						   true, false, false, true ) ||
		 count != 9 ) {
		return false;
	}
	idDict images;
	idStr &fx = media.effects;
	fx		  = "effect effects/" + media.root + "\n{\nsize 2048\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.line || stage.model ||
			 !RunnerMineStage( i, stage.light, stage.shake, stage.sound, stage.tail, stage.physics, stage.decal,
							   stage.shaderTime ) ) {
			return false;
		}
		if ( stage.shaderTime ) {
			idStr sheet;
			if ( stage.refCount != 1 || stage.refs[ 0 ].Icmp( "gfx/exp/rocket_explosion" ) ||
				 !RunnerExplosionSheets( media, 6, sheet, true, true ) ) {
				return false;
			}
			RunnerParticle( fx, stage, i, media.root + "_frame0", multiplayer, NULL, false, sheet );
		} else if ( stage.decal ) {
			if ( !RunnerBurnMark( media, stage ) ) {
				return false;
			}
		} else if ( stage.sound ) {
			if ( !RunnerExplosionSound( media, stage, i, multiplayer ) ) {
				return false;
			}
		} else if ( !RunnerExplosionParticle( media, stage, i, images, multiplayer, "" ) ) {
			return false;
		}
	}
	fx += "}\n";
	return media.Publish( true );
}

static bool ExportRunnerExplosion( const char *base, assetSet_t &assets, const idStr &root, const char *path, bool ion,
								   bool multiplayer, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	flybyMedia_t media = { assets, work, output, owned, root, "", "", "" };
	if ( ion ) {
		// Academy's arena runner selects the same shot graph as the
		// campaign cannon, without its separate death effect.
		return IonFireEffect( assets, root, media.sounds, media.materials, work, output, owned, "", multiplayer ) &&
			   PublishSceneMedia( "materials/" + root + ".mtr", media.materials.c_str( ), media.materials.Length( ),
								  output, owned ) &&
			   PublishSceneMedia( RunnerSoundBank( root ), media.sounds.c_str( ), media.sounds.Length( ), output,
								  owned );
	}
	if ( !idStr::Icmp( path, "tripmine/explosion" ) ) {
		return ExportRunnerMine( media, path, multiplayer );
	}
	// Standalone fx_runners have no fighter break sound or falling bomb.
	if ( !idStr::Icmp( path, "explosions/fighter_explosion2" ) ) {
		return FighterExplosion( media, base, false, "" ) && media.Publish( true );
	}
	if ( !idStr::Icmp( path, "ships/tiebomber_explosion2" ) ) {
		return BomberExplosion( media, "" ) && media.Publish( true );
	}
	if ( !idStr::Icmp( path, "env/huge_explosion" ) || !idStr::Icmp( path, "explosion1" ) ) {
		blastBank_t bank;
		return RunnerBlast( media, bank, path, "", multiplayer ) && media.Publish( true );
	}
	// Both releases author the same explosion2 stages. Directed sparks
	// use the same particle, tail and sound fields plus an initial line.
	const bool	  ship		= !idStr::Icmp( path, "ships/ship_explosion2" );
	const bool	  wedge		= ship || !idStr::Icmp( path, "explosions/wedge_explosion1" );
	const bool	  takeoff	= !idStr::Icmp( path, "cinematics/takeoff" );
	const bool	  hugeJK3	= !idStr::Icmp( path, "explosions/hugeexplosion1" );
	const bool	  smokeWall = !idStr::Icmp( path, "env/smoke_wall" );
	runnerStage_t stages[ 14 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, true, false, true, wedge,
						   takeoff, hugeJK3, smokeWall || !idStr::Icmp( path, "cinematics/hugesparks" ) ) ||
		 ( wedge	 ? count != 14
		   : takeoff ? count != 9
		   : hugeJK3 ? count != 10
					 : count > 8 ) ) {
		return false;
	}
	idDict images;
	idStr &fx = media.effects;
	idStr  sheets;
	fx = "effect effects/" + root + ( wedge || hugeJK3 ? "\n{\nsize 2048\n" : "\n{\nsize 512\n" );
	for ( int i = 0; i < count; ++i ) {
		runnerStage_t &stage = stages[ i ];
		if ( stage.absoluteVelocity && !stage.absoluteAccel && RunnerWorldVelocity( false, stage.acceleration ) ) {
			stage.absoluteAccel = true;
		}
		if ( stage.electricity || stage.oriented != takeoff || stage.model != ( wedge && i == 5 ) ||
			 stage.decal != ( hugeJK3 && i == 9 ) || stage.ring != ( wedge && ( i == 11 || i == 12 ) ) ) {
			return false;
		}
		if ( stage.ring ) {
			if ( !RunnerWedgeRing( media, stage, i ) ) {
				return false;
			}
			continue;
		}
		if ( stage.model ) {
			if ( !RunnerProbeLegs( base, media, stage, i, multiplayer ) ) {
				return false;
			}
			continue;
		}
		if ( wedge && i == 8 ) {
			const bool rocketFirst = ship;
			if ( !stage.shaderTime || stage.refCount != 2 ||
				 stage.refs[ rocketFirst ? 1 : 0 ].Icmp( "gfx/exp/explosion1" ) ||
				 stage.refs[ rocketFirst ? 0 : 1 ].Icmp( "gfx/exp/rocket_explosion" ) ||
				 ( sheets.IsEmpty( ) && !RunnerExplosionSheets( media, 6, sheets, rocketFirst ) ) ) {
				return false;
			}
			RunnerParticle( fx, stage, i, root + "_frame0", multiplayer, NULL, false, sheets );
			continue;
		}
		if ( stage.sound || stage.decal ) {
			if ( stage.sound ? !RunnerExplosionSound( media, stage, i, multiplayer )
							 : !RunnerBurnMark( media, stage ) ) {
				return false;
			}
			continue;
		}

		if ( !RunnerExplosionParticle( media, stage, i, images, multiplayer, "" ) ) {
			return false;
		}
	}
	fx += "}\n";
	// A shake-only runner has no material bank or sound declaration.
	if ( count == 1 && stages[ 0 ].shake ) {
		return PublishSceneMedia( "effects/" + root + ".fx", fx.c_str( ), fx.Length( ), output, owned );
	}
	return media.Publish( true );
}

static bool RunnerAlphaSheet( flybyMedia_t &media, idStr &frames ) {
	// shaders/explosions.shader uses two offset one-shot lists. Reuse
	// exp1a_6 while it holds, then fade into the shared rocket frame.
	frames = "ravenAlphaSheet 8 3\n";
	for ( int i = 0; i < 8; ++i ) {
		const idStr suffix = va( "_frame%d", RunnerAlphaSheetSlot( i ) );
		if ( RunnerAlphaSheetSlot( i ) != RunnerAlphaSheetSlot( i - 1 ) ) {
			const char *image = i == 7 ? "gfx/exp/rocketa_8.tga" : va( "gfx/exp/exp1a_%d.tga", i + 3 );
			if ( !media.Image( suffix, image, true ) ) {
				return false;
			}
		}
		if ( i ) {
			frames += "ravenMaterial \"" + media.root + suffix + "\"\n";
		}
	}
	return true;
}

static bool RunnerMeteorImpact( flybyMedia_t &media ) {
	runnerStage_t stages[ 6 ];
	int			  count;
	idStr		  frames;
	if ( !ReadRunnerGraph( media.assets, "effects/env/meteor_explosion.efx", stages, count, media.work, true, false,
						   true, false, false, true ) ||
		 count != 6 || !stages[ 0 ].cylinder || !stages[ 1 ].shake || !stages[ 2 ].sound || !stages[ 3 ].sound ||
		 !stages[ 4 ].decal || !RunnerAlphaSheet( media, frames ) ) {
		return false;
	}
	idStr &fx = media.effects;
	fx += "effect effects/" + media.root + "_impact\n{\nsize 1024\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( i == 0 || i == 5 ) {
			if ( !stage.alpha || !stage.shaderTime || stage.refCount != 1 ||
				 stage.refs[ 0 ].Icmp( "gfx/exp/explosion1_a" ) ) {
				return false;
			}
			RunnerParticle( fx, stage, i, media.root + "_frame0", false, NULL, false, frames );
		} else if ( stage.shake ) {
			RotorPrimitive( fx, stage, i, "", false );
		} else if ( stage.sound ) {
			// Two separate CHAN_AUTO requests choose from the same three
			// samples, with lessAttenuation set only on the first request.
			if ( !RunnerExplosionSound( media, stage, i, false ) ) {
				return false;
			}
		} else if ( !RunnerBurnMark( media, stage ) ) {
			return false;
		}
	}
	fx += "}\n";
	return true;
}

static bool ExportRunnerMeteor( const char *base, assetSet_t &assets, const idStr &root, const char *path,
								uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	flybyMedia_t  media = { assets, work, output, owned, root, "", "", "" };
	runnerStage_t stages[ 4 ], trail[ 3 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, true ) || count != 4 ||
		 !stages[ 3 ].sound || !stages[ 3 ].lessAttenuation ) {
		return false;
	}
	const runnerStage_t &body = stages[ 0 ];
	if ( !body.model || !body.emits || !body.physics || !body.expensivePhysics || !body.impactKills || body.useBBox ||
		 body.death || body.refCount != 1 || body.refs[ 0 ].Icmp( "models/chunks/rock/rock2_4.md3" ) ||
		 body.impactFx.Icmp( "env/meteor_explosion" ) ||
		 ( body.emitFx.Icmp( "env/meteor_trail" ) && body.emitFx.Icmp( "env/meteor_trail_big" ) ) ||
		 !ReadRunnerGraph( assets, "effects/" + body.emitFx + ".efx", trail, count, work ) || count != 3 ||
		 !ExportStaticMd3( base, body.refs[ 0 ], NULL, &owned, NULL, NULL, true ) || !RunnerMeteorImpact( media ) ) {
		return false;
	}
	idDict		images;
	const idStr name = "effects/" + root;
	idStr	   &fx	 = media.effects;
	fx += "effect " + name + "_trail\n{\nsize 256\n";
	for ( int i = 0; i < count; ++i ) {
		if ( !RunnerExplosionParticle( media, trail[ i ], i, images, false, "_trail" ) ) {
			return false;
		}
	}
	// FxScheduler supplies the signed local acceleration and CEmitter
	// traces a point, even when the attached MD3 is eight times larger.
	fx += "}\neffect " + name + "\n{\nsize 65536\n";
	const idStr binding =
		va( "ravenPointEmitter %g,%g %g,%g \"%s_trail\"\nimpact { remove 1 effect \"%s_impact\" }\n", body.density[ 0 ],
			body.density[ 1 ], body.variance[ 0 ], body.variance[ 1 ], name.c_str( ), name.c_str( ) );
	RotorPrimitive( fx, body, 0, body.refs[ 0 ], false, binding );
	for ( int i = 1; i < 3; ++i ) {
		if ( !RunnerExplosionParticle( media, stages[ i ], i, images, false, "" ) ) {
			return false;
		}
	}
	// Keep the launch cue distinct from both impact shaders.
	if ( !RunnerExplosionSound( media, stages[ 3 ], 6, false ) ) {
		return false;
	}
	fx += "}\n";
	return media.Publish( true );
}

// Both Academy DeathFX paths request the same one-shot. Its repeatDelay
// applies only to looping runners. The sound belongs to the graph.
static bool ExportRunnerProbeBlast( const char *base, assetSet_t &assets, const idStr &root, const char *member,
									bool multiplayer, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	flybyMedia_t  media = { assets, work, output, owned, root, "", "", "" };
	runnerStage_t stages[ 12 ];
	int			  count;
	idStr		  frames;
	if ( !ReadRunnerGraph( assets, member, stages, count, work, true, false, true ) || count != 12 ||
		 !RunnerAlphaSheet( media, frames ) ) {
		return false;
	}
	idDict materials;
	idStr &fx = media.effects;
	fx		  = "effect effects/" + root + "\n{\nsize 1024\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.light != ( i == 2 ) || stage.shake != ( i == 4 ) || stage.sound != ( i == 5 ) ||
			 stage.tail != ( i == 6 || i == 7 ) || stage.model != ( i == 9 ) || stage.line || stage.electricity ) {
			return false;
		}
		if ( i == 0 || i == 10 ) {
			if ( !stage.alpha || !stage.shaderTime || stage.refCount != 1 ||
				 stage.refs[ 0 ].Icmp( "gfx/exp/explosion1_a" ) ) {
				return false;
			}
			RunnerParticle( fx, stage, i, root + "_frame0", multiplayer, NULL, false, frames );
		} else if ( stage.shake ) {
			RotorPrimitive( fx, stage, i, "", multiplayer );
		} else if ( stage.light ) {
			RunnerParticle( fx, stage, i, "", multiplayer );
		} else if ( stage.sound ) {
			if ( stage.refCount != 1 || !RunnerAudio( assets, root + "_boom", stage.refs, 1, multiplayer,
													  stage.lessAttenuation, media.sounds, work, output, owned ) ) {
				return false;
			}
			RunnerSound( fx, stage, root + "_boom" );
		} else if ( stage.model ) {
			if ( !RunnerProbeLegs( base, media, stage, i, multiplayer ) ) {
				return false;
			}
		} else if ( i == 8 ) {
			if ( stage.refCount != 3 || !stage.sphere || !stage.radial || !stage.alpha ) {
				return false;
			}
			for ( int j = 0; j < 3; ++j ) {
				if ( stage.refs[ j ].Icmp( va( "gfx/misc/probechunk0%d", j + 1 ) ) ||
					 !media.Image( va( "_chunk%d", j ), stage.refs[ j ] + ".tga", true ) ) {
					return false;
				}
			}
			const idStr second		 = root + "_chunk1";
			const idStr third		 = root + "_chunk2";
			const char *alternates[] = { second.c_str( ), third.c_str( ) };
			RunnerParticle( fx, stage, i, root + "_chunk0", multiplayer, alternates );
		} else if ( i == 11 ) {
			if ( stage.refCount != 1 || stage.refs[ 0 ].Icmp( "gfx/effects/whiteFlare" ) ||
				 !media.Image( "_flare", "gfx/effects/whiteflare.jpg" ) ) {
				return false;
			}
			RunnerParticle( fx, stage, i, root + "_flare", multiplayer );
		} else {
			if ( stage.refCount != 1 || !RotorMaterial( media, materials, stage.refs[ 0 ], stage.alpha ) ) {
				return false;
			}
			const idStr material = materials.GetString( stage.refs[ 0 ] );
			if ( stage.tail ) {
				RotorPrimitive( fx, stage, i, material, multiplayer );
			} else {
				RunnerParticle( fx, stage, i, material, multiplayer );
			}
		}
	}
	fx += "}\n";
	return media.Publish( true );
}

static bool ExportAcademyProbeExplosion( const char *base, assetSet_t &assets, const idStr &root, bool multiplayer,
										 uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	return ExportRunnerProbeBlast( base, assets, root, "effects/explosions/probeexplosion1.efx", multiplayer, work,
								   output, owned );
}

// Both droidexplosion1 graphs select between two additive one-shot
// sequences at birth. Their terminal black images have no additive pass.
static bool ExportDroidExplosion( assetSet_t &assets, const idStr &root, const char *path, bool multiplayer,
								  uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	flybyMedia_t  media = { assets, work, output, owned, root, "", "", "" };
	runnerStage_t stages[ 10 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, true, false, true ) ||
		 count != 10 ) {
		return false;
	}
	idStr sheets;
	if ( !RunnerExplosionSheets( media, 9, sheets ) ) {
		return false;
	}
	idDict materials;
	idStr &fx = media.effects;
	fx		  = "effect effects/" + root + "\n{\nsize 1024\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.light != ( i == 2 ) || stage.shake != ( i == 4 ) || stage.sound != ( i == 5 ) ||
			 stage.tail != ( i == 6 || i == 7 ) || stage.model || stage.line || stage.electricity ) {
			return false;
		}
		if ( i == 0 || i == 9 ) {
			if ( !stage.shaderTime || stage.refCount != 2 || stage.refs[ 0 ].Icmp( "gfx/exp/explosion1" ) ||
				 stage.refs[ 1 ].Icmp( "gfx/exp/slower_rocket_explosion" ) ) {
				return false;
			}
			RunnerParticle( fx, stage, i, root + "_frame0", multiplayer, NULL, false, sheets );
		} else if ( stage.shake ) {
			RotorPrimitive( fx, stage, i, "", multiplayer );
		} else if ( stage.light ) {
			RunnerParticle( fx, stage, i, "", multiplayer );
		} else if ( stage.sound ) {
			if ( stage.refCount != 1 || !RunnerAudio( assets, root + "_boom", stage.refs, stage.refCount, multiplayer,
													  false, media.sounds, work, output, owned ) ) {
				return false;
			}
			RunnerSound( fx, stage, root + "_boom" );
		} else {
			if ( stage.refCount != 1 || !RotorMaterial( media, materials, stage.refs[ 0 ], stage.alpha ) ) {
				return false;
			}
			const idStr material = materials.GetString( stage.refs[ 0 ] );
			if ( stage.tail ) {
				if ( !stage.sphere || !stage.radial ) {
					return false;
				}
				RotorPrimitive( fx, stage, i, material, multiplayer );
			} else {
				RunnerParticle( fx, stage, i, material, multiplayer );
			}
		}
	}
	fx += "}\n";
	return media.Publish( true );
}
