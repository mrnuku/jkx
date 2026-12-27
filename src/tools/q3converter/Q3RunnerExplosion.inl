// The droid and Wedge bursts pick one of two additive image sequences at
// birth. The original one-shot shaders run the rocket sequence at different
// speeds, then both passes terminate in black.
static bool RunnerExplosionSheets( flybyMedia_t &media, int rocketRate, idStr &sheets ) {
	sheets = va( "ravenSheets 7 7 %d\n", rocketRate );
	for ( int i = 0; i < 14; ++i ) {
		const idStr suffix = va( "_frame%d", i );
		const idStr member = va( "gfx/exp/%s_%d.jpg", i < 7 ? "exp1" : "rocket", i % 7 + 1 );
		if ( !media.Image( suffix, member ) ) {
			return false;
		}
		if ( i ) {
			sheets += "ravenMaterial \"" + media.root + suffix + "\"\n";
		}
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
	// Both releases author the same explosion2 stages. Directed sparks
	// use the same particle, tail and sound fields plus an initial line.
	const bool	  wedge = !idStr::Icmp( path, "explosions/wedge_explosion1" );
	runnerStage_t stages[ 14 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, true, false, true,
						   wedge ) ||
		 ( wedge ? count != 14 : count > 8 ) ) {
		return false;
	}
	idDict images;
	idStr &fx = media.effects;
	fx		  = "effect effects/" + root + ( wedge ? "\n{\nsize 2048\n" : "\n{\nsize 512\n" );
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.electricity || stage.lessAttenuation || stage.model != ( wedge && i == 5 ) ||
			 stage.ring != ( wedge && ( i == 11 || i == 12 ) ) ) {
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
			idStr sheets;
			if ( !stage.shaderTime || stage.refCount != 2 || stage.refs[ 0 ].Icmp( "gfx/exp/explosion1" ) ||
				 stage.refs[ 1 ].Icmp( "gfx/exp/rocket_explosion" ) || !RunnerExplosionSheets( media, 6, sheets ) ) {
				return false;
			}
			RunnerParticle( fx, stage, i, root + "_frame0", multiplayer, NULL, false, sheets );
			continue;
		}
		if ( stage.sound ) {
			// A pulse selects a sample only after range and count admission.
			// Resolve the shipped spark*.mp3 requests against the WAV bank.
			const idStr shader = root + va( "_cue%d", i );
			if ( !RunnerAudio( assets, shader, stage.refs, stage.refCount, multiplayer, false, media.sounds, work,
							   output, owned ) ) {
				return false;
			}
			RunnerSound( fx, stage, shader );
			continue;
		}

		idStr		material[ 4 ];
		const char *alternates[ 3 ] = { };
		if ( stage.refCount > 4 ) {
			return false;
		}
		for ( int j = 0; j < stage.refCount; ++j ) {
			const idStr &ref = stage.refs[ j ];
			material[ j ]	 = images.GetString( ref );
			if ( material[ j ].IsEmpty( ) ) {
				const idStr suffix = va( "_s%d_%d", i, j );
				// steam_jet's snowpuff2 is additive despite its TGA source.
				assetReference_t source;
				const idStr member = ref + ( stage.alpha || !assets.Find( ref + ".jpg", source ) ? ".tga" : ".jpg" );
				if ( ref.Icmpn( "gfx/", 4 ) || !media.Image( suffix, member, stage.alpha ) ) {
					return false;
				}
				material[ j ] = root + suffix;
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
			RotorPrimitive( fx, stage, i, material[ 0 ], multiplayer, NULL, alternates );
		} else {
			RunnerParticle( fx, stage, i, material[ 0 ], multiplayer, alternates );
		}
	}
	fx += "}\n";
	return media.Publish( true );
}

// Both Academy DeathFX paths request the same one-shot. Its repeatDelay
// applies only to looping runners. The sound belongs to the graph.
static bool ExportAcademyProbeExplosion( const char *base, assetSet_t &assets, const idStr &root, bool multiplayer,
										 uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	flybyMedia_t  media = { assets, work, output, owned, root, "", "", "" };
	runnerStage_t stages[ 12 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, "effects/explosions/probeexplosion1.efx", stages, count, work, true, false, true ) ||
		 count != 12 ) {
		return false;
	}
	// shaders/explosions.shader uses two offset one-shot lists. Reuse
	// exp1a_6 while it holds, then fade into the shared rocket frame.
	idStr frames = "ravenAlphaSheet 8 3\n";
	for ( int i = 0; i < 8; ++i ) {
		const idStr suffix = va( "_frame%d", Min( i, 3 ) + ( i == 7 ? 1 : 0 ) );
		if ( i < 4 || i == 7 ) {
			const char *image = i == 7 ? "gfx/exp/rocketa_8.tga" : va( "gfx/exp/exp1a_%d.tga", i + 3 );
			if ( !media.Image( suffix, image, true ) ) {
				return false;
			}
		}
		if ( i ) {
			frames += "ravenMaterial \"" + root + suffix + "\"\n";
		}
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
