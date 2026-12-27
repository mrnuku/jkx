static bool ExportRunnerExplosion( assetSet_t &assets, const idStr &root, const char *path, bool ion, bool multiplayer,
								   uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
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
	runnerStage_t stages[ 8 ];
	int			  count;
	if ( !ReadRunnerGraph( assets, idStr( "effects/" ) + path + ".efx", stages, count, work, true, false, true ) ) {
		return false;
	}
	idDict images;
	idStr &fx = media.effects;
	fx		  = "effect effects/" + root + "\n{\nsize 512\n";
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.model || stage.electricity || stage.lessAttenuation ) {
			return false;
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
				const idStr member = ref + ( stage.alpha ? ".tga" : ".jpg" );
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
	idStr sheets = "ravenSheets 7 7 9\n";
	for ( int i = 0; i < 14; ++i ) {
		const idStr suffix = va( "_frame%d", i );
		const idStr member = va( "gfx/exp/%s_%d.jpg", i < 7 ? "exp1" : "rocket", i % 7 + 1 );
		if ( !media.Image( suffix, member ) ) {
			return false;
		}
		if ( i ) {
			sheets += "ravenMaterial \"" + root + suffix + "\"\n";
		}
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
