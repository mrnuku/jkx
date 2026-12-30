// Copyright (C) 2026 JKX
// Raven moved the orientation alias from fxTarget to target in Academy.
// Keep the original target strings too: the server resolves a moving marker
// at link time. The BSP origin covers point markers removed after spawning.
static bool WriteEffectRunner( mapWriter_t &out, const mapSettings_t &settings, int i, uint64_t &work ) {
	const entityView_t	 &entities = *settings.entities;
	const bool			  mp	   = settings.multiplayerArena;
	if ( ScriptOwnsRunner( mp, settings.scriptRunners, settings.scriptRunnerCount, i ) ) {
		return true;
	}
	const entityString_t *file = entities.EffectRunnerFile( i, mp );
	if ( !file || !file->length ) {
		// The scene media pass diagnoses missing fxFile before map output.
		return true;
	}
	float origin[ 3 ] = { };
	float angles[ 3 ] = { };
	bool  found;
	int	  flags;
	if ( !entities.Vector( i, "origin", origin, found ) || !ShooterFlags( entities, i, flags ) ) {
		return false;
	}
	if ( mp ) {
		if ( !SourceAngles( entities, i, angles ) ) {
			return false;
		}
		out.Text( "{\n\"classname\" \"arena_fx_runner\"\n\"name\" \"q3_fx_runner_" );
	} else {
		// SP_fx_runner overwrites even authored vector angles. Only a scalar
		// angle overrides UP, including an explicit yaw of zero.
		if ( !entities.Scalar( i, "angle", angles[ 1 ], found ) ) {
			return false;
		}
		if ( !found ) {
			angles[ 0 ] = -90.0f;
		}
		out.Text( "{\n\"classname\" \"fx_runner\"\n\"name\" \"q3_fx_" );
	}
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n\"spawnflags\" \"" );
	out.Integer( flags );
	out.Text( "\"\n" );
	out.VectorKey( "origin", origin );
	out.VectorKey( "source_angles", angles );
	if ( !mp && settings.directMotions ) {
		if ( !WriteTargetString( out, entities, i, "script_targetname", "source_script_targetname" ) ) {
			return false;
		}
		for ( int j = 0; j < settings.directMotions->Num( ); ++j ) {
			const mapDirectMotion_t &motion = ( *settings.directMotions )[ j ];
			if ( motion.sourceEntity == i ) {
				WriteNamedRoffs( out, motion.tracks );
				break;
			}
		}
	}
	const bool academy = settings.academyScene;
	if ( !mp && !out.SkillExclusions( flags >> 8 ) ) {
		return false;
	}
	out.Text( !mp || academy ? "\"mins\" \"-32 -32 -32\"\n\"maxs\" \"32 32 32\"\n"
							 : "\"mins\" \"-8 -8 -8\"\n\"maxs\" \"8 8 8\"\n" );
	if ( !WriteTargetValue( out, entities, file, "fxFile", false ) ) {
		return false;
	}
	const char *const pairs[][ 2 ] = { { "classname", "source_classname" },
									   { "targetname", "source_targetname" },
									   { "target", "source_target" },
									   { "target2", "source_target2" },
									   { "fxTarget", "fxTarget" },

									   { "delay", "delay" },
									   { "random", "random" },
									   { "splashDamage", "splashDamage" },
									   { "splashRadius", "splashRadius" },
									   { "soundSet", "soundSet" },
									   { "inactive", "inactive" } };
	for ( const char *const( &pair )[ 2 ] : pairs ) {
		if ( !WriteTargetString( out, entities, i, pair[ 0 ], pair[ 1 ] ) ) {
			return false;
		}
	}
	const entityString_t *aim		  = entities.Find( i, !mp || academy ? "target" : "fxTarget" );
	char				  name[ 256 ] = { };
	if ( aim && !entities.CopyString( *aim, name, sizeof( name ) ) ) {
		return false;
	}
	bool needAim = *name != 0;
	bool needSky = academy;
	for ( int j = 1; j < entities.Count( ) && ( needAim || needSky ); ++j ) {
		const uint64_t cost = uint64_t( entities.Entity( j )->pairCount ) + 1;
		if ( work < cost ) {
			return false;
		}
		work -= cost;
		const entityString_t *alias = entities.Find( j, "targetname" );
		const entityString_t *type	= entities.Find( j, "classname" );
		if ( needAim && alias && entities.Equal( *alias, name ) &&
			 ( mp || !type || !entities.Equal( *type, "info_null" ) ) ) {
			if ( !WriteTargetString( out, entities, j, "origin", "aim_origin" ) ) {
				return false;
			}
			needAim = false;
		}
		if ( needSky && type && entities.Equal( *type, "misc_skyportal" ) ) {
			if ( !WriteTargetString( out, entities, j, "origin", "source_skyportal" ) ) {
				return false;
			}
			needSky = false;
		}
	}
	WriteVolumeCues( out, settings, i );
	return out.Text( "}\n" );
}
