// Copyright (C) 2026 JKX
// SiegeItemRespawnEffect uses independent casts at both ends of a return.
// Unlike the ordinary Force drain bolts, these bolts never trace a target.
static void SiegeBolt( idStr &fx, const runnerStage_t &stage, int i, const idStr &material ) {
	RunnerBurst( fx, stage, "bolt", i );
	fx += "locked ";
	fx += va( "electricity { ravenStep 20 grow taper intensity %g,%g jitterRate 60 jitterSize 3,7,7 "
			  "duration %g,%g %s material \"%s\"\n",
			  stage.intensity[ 0 ], stage.intensity[ 1 ], stage.life[ 0 ] * 0.001f, stage.life[ 1 ] * 0.001f,
			  stage.alpha ? "" : "blend add", material.c_str( ) );
	RunnerSpriteMotion( fx, stage, true );
	fx += va( "start { size { line %g,%g } fade { line %g,%g } ", stage.size[ 0 ], stage.size[ 1 ], stage.fade[ 0 ],
			  stage.fade[ 1 ] );
	RunnerVector( fx, "length", stage.origin2 );
	RunnerVector( fx, "tint", stage.tint, stage.pairedTint ? "line" : "box" );
	fx += "} motion { size { envelope linear } fade { envelope linear } }\n";
	fx += va( "end { size { line 1,1 } fade { line %g,%g } } } }\n", stage.fadeEnd[ 0 ], stage.fadeEnd[ 1 ] );
}

static bool SiegeMaterial( flybyMedia_t &media, const runnerStage_t &stage, int index, idDict &published,
						   idStr &name ) {
	const idStr &shader = stage.refs[ index ];
	idStr		 suffix = shader;
	suffix.StripPath( );
	suffix.ToLower( );
	suffix = "_" + suffix;
	name   = media.root + suffix;
	if ( published.FindKey( shader ) ) {
		return true;
	}
	const bool line	 = !shader.Icmp( "gfx/misc/rline" );
	idStr	   image = shader + ( line || !shader.Icmp( "gfx/misc/dotfill_a" ) ? ".tga" : ".jpg" );
	image.ToLower( );
	if ( !PanelImage( media.assets, media.root, suffix, image,
					  line			? "gl_one, gl_one_minus_src_alpha"
					  : stage.alpha ? "blend"
									: "add",
					  "vertexColor", media.materials, media.work, media.output, media.owned ) ) {
		return false;
	}
	published.SetBool( shader, true );
	return true;
}

static bool SiegeEffect( flybyMedia_t &media, const idStr &member ) {
	runnerStage_t stages[ 7 ];
	int			  count;
	if ( !ReadRunnerGraph( media.assets, member, stages, count, media.work, true, true ) ) {
		return false;
	}
	idStr &fx = media.effects;
	fx		  = "effect effects/" + media.root + "\n{\nsize 1024\n";
	idDict published;
	for ( int i = 0; i < count; ++i ) {
		const runnerStage_t &stage = stages[ i ];
		if ( stage.model || stage.tail || stage.refCount > 2 ) {
			return false;
		}
		if ( stage.shake ) {
			RotorPrimitive( fx, stage, i, "", true );
			continue;
		}
		if ( stage.light ) {
			RunnerParticle( fx, stage, i, "", true );
			continue;
		}
		if ( stage.sound ) {
			if ( stage.refCount != 1 || stage.refs[ 0 ].Icmp( "sound/weapons/explosions/smalldebris.wav" ) ||
				 !RunnerAudio( media.assets, media.root + "_sound", stage.refs, stage.refCount, true,
							   stage.lessAttenuation, media.sounds, media.work, media.output, media.owned ) ) {
				return false;
			}
			RunnerSound( fx, stage, media.root + "_sound" );
			continue;
		}
		idStr material;
		if ( !SiegeMaterial( media, stage, 0, published, material ) ) {
			return false;
		}
		if ( stage.electricity ) {
			if ( stage.refCount != 1 || stage.traceEnd || !stage.grow || !stage.taper || stage.origin2[ 0 ] <= 0 ) {
				return false;
			}
			SiegeBolt( fx, stage, i, material );
		} else {
			// CG creates each delayed console glow separately. Each birth
			// picks its own steam shader without consuming server randomness.
			idStr second;
			if ( stage.refCount == 2 && !SiegeMaterial( media, stage, 1, published, second ) ) {
				return false;
			}
			const char *alternates[] = { second.c_str( ) };
			RunnerParticle( fx, stage, i, material, true, alternates );
		}
	}
	fx += "}\n";
	return media.Publish( true );
}

static bool ExportSiegeEffects( const entityView_t &entities, int i, const idStr &root, assetSet_t &assets,
								idDict &published, idList<mapVolumeCue_t> &cues, uint64_t &work, uint64_t &output,
								idList<idStr> &owned ) {
	static const char *const graphs[] = { "explosions/explosion1_console.efx", "mp/drainwide_new.efx",
										  "mp/bluecrystalrespawn.efx",		   "mp/redcrystalrespawn.efx",
										  "mp/greencrystalrespawn.efx",		   "mp/scepterrespawn.efx" };
	const char *const		 keys[]	  = { "deathfx", "respawnfx" };
	for ( const char *key : keys ) {
		char path[ 512 ];
		if ( !entities.CopyAssetPath( i, key, path, sizeof( path ) ) ) {
			return false;
		}
		if ( !path[ 0 ] ) {
			continue;
		}
		const bool	death = !idStr::Icmp( key, "deathfx" );
		const char *graph = NULL;
		for ( const char *source : graphs ) {
			if ( !idStr::Icmp( path, source ) ) {
				graph = source;
				break;
			}
		}
		if ( !graph ) {
			common->Warning( "jkxQ3Convert: unsupported Siege %s '%s' at %d", key, path, i );
			continue;
		}
		idStr leaf = graph;
		leaf.StripPath( );
		leaf.StripFileExtension( );
		const idStr name = root + "_" + leaf;
		if ( !published.FindKey( name ) ) {
			flybyMedia_t media = { assets, work, output, owned, name, "", "", "" };
			if ( !SiegeEffect( media, idStr( "effects/" ) + graph ) ) {
				return false;
			}
			published.SetBool( name, true );
		}
		if ( !RotorCue( cues, i, death ? "fx_death" : "fx_respawn", "effects/" + name ) ) {
			return false;
		}
	}
	return true;
}
