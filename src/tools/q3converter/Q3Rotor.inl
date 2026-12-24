static bool RotorCue( idList<mapVolumeCue_t> &cues, int i, const char *key, const idStr &name ) {
	mapVolumeCue_t cue = { };
	if ( cues.Num( ) >= 16384 || name.Length( ) >= int( sizeof( cue.shader ) ) ) {
		return false;
	}
	cue.sourceEntity = i;
	cue.key			 = key;
	idStr::Copynz( cue.shader, name, sizeof( cue.shader ) );
	cues.Append( cue );
	return true;
}

static bool ExportChunkBank( const char *base, const idStr &root, const idStr &name, assetSet_t &assets, uint64_t held,
							 uint64_t &work, uint64_t &output, idList<idStr> &owned, bool arena ) {
	idStr			  def  = "entityDef " + name + "\n{\n";
	mapScriptRunner_t pose = { };
	for ( float &factor : pose.placedScale ) {
		factor = 1;
	}
	// CG_RegisterGraphics swaps the two metal banks. Keep filenames intact
	// here so CG_Chunks' material selection can make the swap exactly once.
	const char *const groups[][ 2 ] = { { "metal1", "metal/metal1" }, { "metal2", "metal/metal2" },
										{ "rock1", "rock/rock1" },	  { "rock2", "rock/rock2" },
										{ "rock3", "rock/rock3" },	  { "crate1", "crate/crate1" },
										{ "crate2", "crate/crate2" }, { "white", "metal/wmetal1" } };
	for ( const char *const( &group )[ 2 ] : groups ) {
		for ( int i = 1; i <= 4; ++i ) {
			const idStr				source = va( "models/chunks/%s_%d.md3", group[ 1 ], i );
			const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
			if ( !ExportStaticMd3( base, source, NULL, &owned, NULL, &placed, true ) ) {
				return false;
			}
			const idStr path = StaticModelPath( source, idVec3( 1, 1, 1 ) );
			def += va( "\"model_%s_%d\" \"%s\"\n", group[ 0 ], i, path.c_str( ) );
		}
	}
	const char *const samples[][ 2 ] = { { "cargo", "sound/weapons/explosions/cargoexplode.wav" },
										 { "metal", "sound/weapons/explosions/glasslcar.wav" },
										 { "rock", "sound/effects/wall_smash.mp3" },
										 { "grate", "sound/effects/grate_destroy.mp3" },
										 { "glass", "sound/weapons/explosions/glassbreak1.wav" },
										 { "crate1", "sound/weapons/explosions/cratebust1.wav" },
										 { "crate2", "sound/weapons/explosions/cratebust2.wav" },
										 { "rockbounce1", "sound/effects/stone_bounce.wav" },
										 { "rockbounce2", "sound/effects/stone_bounce2.wav" },
										 { "metalbounce1", "sound/effects/metal_bounce.mp3" },
										 { "metalbounce2", "sound/effects/metal_bounce2.mp3" },
										 { "spark1", "sound/ambience/spark1.wav" },
										 { "spark2", "sound/ambience/spark2.wav" },
										 { "spark3", "sound/ambience/spark3.wav" },
										 { "spark4", "sound/ambience/spark4.wav" },
										 { "spark5", "sound/ambience/spark5.wav" },
										 { "spark6", "sound/ambience/spark6.wav" } };
	idStr			  sounds;
	for ( const char *const( &sample )[ 2 ] : samples ) {
		const idStr shader = root + "_" + sample[ 0 ];
		if ( !TurretSound( assets, shader, sample[ 1 ], false, sounds, work, output, owned ) ) {
			return false;
		}
		def += va( "\"snd_%s\" \"sound/%s\"\n", sample[ 0 ], shader.c_str( ) );
	}
	if ( arena && !ExportRotorEffects( assets, root, def, work, output, owned ) ) {
		return false;
	}
	def += "}\n";
	return PublishSceneMedia( "sound/" + root + ".sndshd", sounds.c_str( ), sounds.Length( ), output, owned ) &&
		   PublishSceneMedia( "def/" + root + ".def", def.c_str( ), def.Length( ), output, owned );
}

static bool ExportRotors( const entityView_t &entities, const char *base, const char *scene, assetSet_t &assets,
						  const campaignRunners_t &campaign, idList<mapVolumeCue_t> &cues, uint64_t held,
						  uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const idStr name   = idStr( outputNamespace.assets ) + "_" + scene + "_chunks";
	const idStr root   = idStr( outputNamespace.assets ) + "/" + scene + "_chunks";
	bool		chunks = false;
	for ( int n = 0; n < campaign.entries.Num( ); ++n ) {
		const mapScriptRunner_t &runner = campaign.entries[ n ];
		const int				 i		= runner.sourceEntity;
		if ( !runner.periodicMover && !runner.siegeBrush ) {
			continue;
		}
		const entityString_t *type	= entities.Find( i, "classname" );
		const bool			  rotor = type && entities.Equal( *type, "func_rotating" );
		if ( !rotor && !runner.siegeBrush ) {
			continue;
		}
		bool				  found;
		const entityString_t *model = entities.Find( i, "model2" );
		if ( model && model->length ) {
			float percent = 0;
			char  path[ 512 ];
			char  source[ 512 ];
			if ( !entities.CopyAssetPath( i, "model2", path, sizeof( path ) ) ||
				 !archiveView_t::Normalize( path, source ) ||
				 ( rotor && !entities.Scalar( i, "model2scale", percent, found ) ) ) {
				return false;
			}
			const float		  scale = RotorModelScale( percent );
			mapScriptRunner_t pose	= { };
			for ( float &factor : pose.placedScale ) {
				factor = scale;
			}
			const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
			if ( !ExportStaticMd3( base, source, NULL, &owned, NULL, &placed, true ) ||
				 !RotorCue( cues, i, "model2", StaticModelPath( source, idVec3( scale, scale, scale ) ) ) ) {
				return false;
			}
		}
		float health = 0;
		if ( rotor && !entities.Scalar( i, "health", health, found ) ) {
			return false;
		}
		if ( rotor && health > -1 && health < 1 ) {
			continue;
		}
		chunks = true;
		if ( !RotorCue( cues, i, "def_chunks", name ) ) {
			return false;
		}
		if ( rotor ) {
			int damage;
			int radius;
			if ( !ArenaBrushInt( entities, i, "splashDamage", damage ) ||
				 !ArenaBrushInt( entities, i, "splashRadius", radius ) ) {
				return false;
			}
			if ( damage && radius ) {
				if ( !RotorCue( cues, i, "snd_explode", "sound/" + root + "_cargo" ) ) {
					return false;
				}
			}
		}
		char effect[ 512 ];
		if ( !entities.CopyAssetPath( i, "playfx", effect, sizeof( effect ) ) ) {
			return false;
		}
		if ( effect[ 0 ] ) {
			idStr leaf;
			if ( !RotorEffectName( effect, leaf ) ) {
				common->Warning( "jkxQ3Convert: unsupported brush playfx '%s' at entity %d", effect, i );
			} else if ( !RotorCue( cues, i, "fx_break", "effects/" + root + "_" + leaf ) ) {
				return false;
			}
		}
	}
	return !chunks || ExportChunkBank( base, root, name, assets, held, work, output, owned, true );
}

static bool ExportCampaignChunks( const char *base, const char *scene, assetSet_t &assets,
								  const campaignRunners_t &campaign, idList<mapVolumeCue_t> &cues, uint64_t held,
								  uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const idStr name   = idStr( outputNamespace.assets ) + "_" + scene + "_chunks";
	const idStr root   = idStr( outputNamespace.assets ) + "/" + scene + "_chunks";
	bool		needed = false;
	for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
		const mapScriptRunner_t &runner = campaign.entries[ i ];
		if ( runner.campaignBrush && !runner.breakableGlass ) {
			if ( !RotorCue( cues, runner.sourceEntity, "def_chunks", name ) ) {
				return false;
			}
			needed = true;
		}
	}
	return !needed || ExportChunkBank( base, root, name, assets, held, work, output, owned, false );
}
