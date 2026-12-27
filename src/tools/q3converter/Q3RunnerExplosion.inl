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
