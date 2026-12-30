// Copyright (C) 2026 JKX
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
							 uint64_t &work, uint64_t &output, idList<idStr> &owned, bool arena,
							 bool campaignBank = false, const shaderLibrary_t *library = NULL ) {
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
			const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output, NULL, library };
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
	if ( !ExportRotorEffects( assets, root, def, work, output, owned, arena, campaignBank ) ) {
		return false;
	}
	def += "}\n";
	return PublishSceneMedia( "sound/" + root + ".sndshd", sounds.c_str( ), sounds.Length( ), output, owned ) &&
		   PublishSceneMedia( "def/" + root + ".def", def.c_str( ), def.Length( ), output, owned );
}

#include "Q3SiegeEffects.inl"

// InitMover records modelindex2 independently of the inline BSP model.
// Export one native mesh for each scaled source and leave collision on the brush.
static bool ExportMoverModels( const bspView_t &bsp, const entityView_t &entities, const char *base, const char *scene,
							   bool multiplayer, assetSet_t &assets, campaignRunners_t &campaign,
							   idList<mapVolumeCue_t> &cues, uint64_t held, uint64_t &work, uint64_t &output,
							   idList<idStr> &owned ) {
	idDict trainModels;
	for ( int n = 0; n < campaign.entries.Num( ); ++n ) {
		mapScriptRunner_t &runner = campaign.entries[ n ];
		const int		   i	  = runner.sourceEntity;
		if ( runner.usableModel <= 0 ||
			 !( runner.worldBrush || runner.periodicMover || runner.brushTrain || runner.slidingDoor ||
				runner.platform || runner.binaryButton || runner.siegeBrush || runner.scriptedMover ) ) {
			continue;
		}
		const entityString_t *model = entities.Find( i, "model2" );
		const entityString_t *type	= entities.Find( i, "classname" );
		if ( !type || !model || !model->length ) {
			continue;
		}
		char path[ 512 ];
		char source[ 512 ];
		if ( !entities.CopyAssetPath( i, "model2", path, sizeof( path ) ) ||
			 !archiveView_t::Normalize( path, source ) ) {
			return false;
		}
		const bool fighter	   = runner.brushTrain && FighterTrain( entities, i );
		const bool skeletal	   = idStr::CheckExtension( source, ".glm" );
		const bool placedModel = runner.placedSource[ 0 ] != 0;
		const bool train	   = TrainRootAttachment( multiplayer, runner.brushTrain, fighter, placedModel, skeletal );
		if ( !train && !MoverModelAttachment( multiplayer, fighter, placedModel, skeletal ) ) {
			continue;
		}
		const bool scaled = entities.Equal( *type, "func_rotating" ) || entities.Equal( *type, "func_static" );
		bool	   found;
		float	   percent = 0;
		if ( multiplayer && outputNamespace.academy && scaled &&
			 !entities.Scalar( i, "model2scale", percent, found ) ) {
			return false;
		}
		bspModel_t hull;
		if ( !bsp.ReadModel( runner.usableModel, hull ) ) {
			return false;
		}
		runner.collisionOnlyMover = !hull.surfaceCount && hull.brushCount > 0;
		if ( train ) {
			trainMotion_t motion = { };
			int			  flags;
			if ( !ArenaBrushInt( entities, i, "spawnflags", flags ) ||
				 !ArenaBrushInt( entities, i, "startframe", motion.first ) ||
				 !ArenaBrushInt( entities, i, "endframe", motion.end ) ) {
				return false;
			}
			motion.loop		= ( flags & 32 ) != 0;
			const idStr key = va( "%s:%d:%d:%d", source, motion.loop, motion.first, motion.end );
			if ( !trainModels.FindKey( key ) ) {
				const idStr stem	  = va( "%s_train_%d", scene, i );
				const float unit[ 3 ] = { 1, 1, 1 };
				if ( !ExportGhoulModel( assets, source, stem, unit, work, output, owned, &motion ) ) {
					common->Warning( "jkxQ3Convert: could not bind train root '%s' at %d", source, i );
					return false;
				}
				trainModels.Set( key, idStr( outputNamespace.assets ) + "_" + stem + "_attachment" );
			}
			if ( !RotorCue( cues, i, "def_train_model", trainModels.GetString( key ) ) ) {
				return false;
			}
			continue;
		}
		const float		  scale	  = MoverModelScale( outputNamespace.academy, multiplayer, scaled, percent );
		const idStr		  mesh	  = StaticModelPath( source, idVec3( scale, scale, scale ) );
		mapScriptRunner_t pose	  = { };
		for ( float &factor : pose.placedScale ) {
			factor = scale;
		}
		const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
		if ( ( owned.FindIndex( mesh ) < 0 && !ExportStaticMd3( base, source, NULL, &owned, NULL, &placed, true ) ) ||
			 !RotorCue( cues, i, "model2", mesh ) ) {
			common->Warning( "jkxQ3Convert: could not export model2 '%s' for entity %d", source, i );
			return false;
		}
	}
	return true;
}

static bool ExportRotors( const entityView_t &entities, const char *base, const char *scene, assetSet_t &assets,
						  const campaignRunners_t &campaign, idList<mapVolumeCue_t> &cues, uint64_t held,
						  uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const idStr name   = idStr( outputNamespace.assets ) + "_" + scene + "_chunks";
	const idStr root   = idStr( outputNamespace.assets ) + "/" + scene + "_chunks";
	bool		chunks = false;
	idDict		siegeEffects;
	for ( int n = 0; n < campaign.entries.Num( ); ++n ) {
		const mapScriptRunner_t &runner = campaign.entries[ n ];
		const int				 i		= runner.sourceEntity;
		if ( runner.siegeItem &&
			 !ExportSiegeEffects( entities, i, root, assets, siegeEffects, cues, work, output, owned ) ) {
			return false;
		}
		if ( !runner.periodicMover && !runner.siegeBrush ) {
			continue;
		}
		const entityString_t *type	= entities.Find( i, "classname" );
		const bool			  rotor = type && entities.Equal( *type, "func_rotating" );
		if ( !rotor && !runner.siegeBrush ) {
			continue;
		}
		bool				  found;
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

// All three users load these meshes without a baked owner transform.
// Preserve the physical MD3 hierarchy in the generated LWO path.
static bool ExportChunkMesh( const char *base, const char *path, assetSet_t &assets, uint64_t held, uint64_t &work,
							 uint64_t &output, idList<idStr> &owned, idStr &name ) {
	char			 source[ 512 ];
	assetReference_t ref;
	name.Clear( );
	if ( !archiveView_t::Normalize( path, source ) || idStr::Icmpn( source, "models/", 7 ) ||
		 !idStr::CheckExtension( source, ".md3" ) || !assets.Find( source, ref ) ) {
		return true;
	}
	name = StaticModelPath( source, idVec3( 1, 1, 1 ) );
	if ( owned.FindIndex( name ) >= 0 ) {
		return true;
	}
	mapScriptRunner_t pose = { };
	for ( float &factor : pose.placedScale ) {
		factor = 1;
	}
	const placedMd3Export_t placed = { pose, assets, held + PathMemory( owned ), work, output };
	return ExportStaticMd3( base, source, NULL, &owned, NULL, &placed, true );
}

#ifdef JKX_SETUP
static bool ExportInstalledChunks( const char *base, assetSet_t &assets, uint64_t &work, uint64_t &output,
								   idList<idStr> &owned ) {
	const idStr title = outputNamespace.assets;
	return ExportChunkBank( base, title + "/chunks", title + "_chunks", assets, 0, work, output, owned, false, true );
}
#endif

static bool ExportCampaignChunks( const entityView_t &entities, const char *base, const char *scene, assetSet_t &assets,
								  const shaderLibrary_t &library, const campaignRunners_t &campaign,
								  idList<mapVolumeCue_t> &cues, uint64_t held, uint64_t &work, uint64_t &output,
								  idList<idStr> &owned ) {
	const bool	installed = InstalledCampaignEffects( assets );
	const idStr title	  = outputNamespace.assets;
	const idStr name	  = installed ? title + "_chunks" : title + "_" + scene + "_chunks";
	const idStr root	  = idStr( outputNamespace.assets ) + "/" + scene + "_chunks";
	bool		needed	  = false;
	for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
		const mapScriptRunner_t &runner = campaign.entries[ i ];
		if ( !idStr::Icmp( runner.sourceModelClass, "misc_model_breakable" ) ) {
			// SP_misc_model_breakable defaults to MAT_NONE. Its optional
			// _c1 sibling is independent of the _d1 and _u1 replacements.
			float material;
			bool  found;
			if ( !entities.Scalar( runner.sourceEntity, "material", material, found ) ) {
				return false;
			}
			if ( !found || material == 8 || material < 0 || material >= 16 ) {
				continue;
			}
			float health;
			if ( !entities.Scalar( runner.sourceEntity, "health", health, found ) ) {
				return false;
			}
			if ( found && health != 0 && runner.placedSource[ 0 ] ) {
				idStr sibling = runner.placedSource;
				sibling.StripFileExtension( );
				sibling += "_c1.md3";
				idStr mesh;
				if ( !ExportChunkMesh( base, sibling, assets, held, work, output, owned, mesh ) ||
					 ( !mesh.IsEmpty( ) && !RotorCue( cues, runner.sourceEntity, "model_chunk", mesh ) ) ) {
					return false;
				}
			}
		} else if ( !runner.campaignBrush || runner.breakableGlass ) {
			continue;
		}
		if ( !RotorCue( cues, runner.sourceEntity, "def_chunks", name ) ) {
			return false;
		}
		needed = true;
	}
	// Loose scenes already own the shader index for these same archives.
	// ExportStaticMd3 accounts for its resident bytes on each of the 32 meshes.
	return !needed || installed ||
		   ( held >= library.MemoryBytes( ) && ExportChunkBank( base, root, name, assets, held - library.MemoryBytes( ),
																work, output, owned, false, false, &library ) );
}

static bool ExportDebrisJK2MP( const entityView_t &entities, const char *base, const char *scene, assetSet_t &assets,
							   const campaignRunners_t &campaign, idList<mapVolumeCue_t> &cues, uint64_t held,
							   uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	const idStr root = idStr( outputNamespace.assets ) + "/" + scene + "_debris";
	idStr		definitions;
	idStr		sounds;
	for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
		const mapScriptRunner_t &runner = campaign.entries[ i ];
		if ( !runner.siegeBrush ) {
			continue;
		}
		const int entity = runner.sourceEntity;
		char	  model[ 512 ];
		char	  sample[ 512 ];
		if ( !entities.CopyAssetPath( entity, "debrismodel", model, sizeof( model ) ) ||
			 !entities.CopyAssetPath( entity, "debrissound", sample, sizeof( sample ) ) ) {
			return false;
		}
		// SP_func_breakable uses strcmp. Unknown case-sensitive names
		// address a specific custom model, not a built-in debris family.
		idStr kind = entities.Find( entity, "debrismodel" ) ? model : "rock";
		if ( kind == "none" ) {
			continue;
		}
		// CG_EntityEvent passes DEBRIS_SPECIALCASE_ROCK to CG_CreateDebris
		// when a positive custom model index could not be resolved.
		if ( kind != "glass" && kind != "wood" && kind != "chunks" && kind != "rock" ) {
			assetReference_t custom;
			if ( !assets.Find( kind, custom ) ) {
				common->Warning( "jkxQ3Convert: unresolved debris model %s on brush %d", kind.c_str( ), entity );
				kind = "rock";
			}
		}
		const int	choices = kind == "glass" || kind == "chunks" ? 6 : kind == "wood" || kind == "rock" ? 3 : 1;
		const idStr name	= idStr( outputNamespace.assets ) + "_" + scene + va( "_debris_%d", entity );
		idStr		fields;
		for ( int slot = 1; slot <= choices; ++slot ) {
			idStr source = kind;
			if ( kind == "rock" ) {
				const char *const sizes[] = { "small", "med", "big" };
				source					  = va( "models/chunks/rock/rock_%s.md3", sizes[ slot - 1 ] );
			} else if ( kind == "glass" ) {
				source = va( "models/chunks/glass/glchunks_%d.md3", slot );
			} else if ( choices > 1 ) {
				source = va( "models/chunks/generic/%s_%d.md3", kind.c_str( ), slot );
			}
			idStr mesh;
			if ( !ExportChunkMesh( base, source, assets, held + definitions.Length( ) + sounds.Length( ), work, output,
								   owned, mesh ) ) {
				return false;
			}
			if ( mesh.IsEmpty( ) ) {
				common->Warning( "jkxQ3Convert: missing debris model %s on brush %d", source.c_str( ), entity );
				continue;
			}
			fields += va( "\"model_debris_%d\" \"%s\"\n", slot, mesh.c_str( ) );
		}
		if ( fields.IsEmpty( ) ) {
			continue;
		}
		if ( sample[ 0 ] ) {
			const idStr		 key = root + va( "_%d", entity );
			assetReference_t ref;
			if ( !ResolveIcarusSound( assets, sample, ref ) ) {
				common->Warning( "jkxQ3Convert: missing debris sound %s on brush %d", sample, entity );
			} else {
				if ( !TurretSound( assets, key, sample, false, sounds, work, output, owned ) ) {
					return false;
				}
				fields += "\"snd_debris\" \"sound/" + key + "\"\n";
			}
		}
		definitions += "entityDef " + name + "\n{\n" + va( "\"debris_models\" \"%d\"\n", choices ) + fields + "}\n";
		if ( !RotorCue( cues, entity, "def_chunks", name ) ) {
			return false;
		}
	}
	return ( sounds.IsEmpty( ) ||
			 PublishSceneMedia( "sound/" + root + ".sndshd", sounds.c_str( ), sounds.Length( ), output, owned ) ) &&
		   ( definitions.IsEmpty( ) ||
			 PublishSceneMedia( "def/" + root + ".def", definitions.c_str( ), definitions.Length( ), output, owned ) );
}
