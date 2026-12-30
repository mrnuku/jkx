// Copyright (C) 2026 JKX
const char *CampaignMachine( const entityView_t &entities, const entityString_t &type, bool academy ) {
	if ( academy && entities.Equal( type, "misc_camera" ) ) {
		return "security_camera";
	}
	if ( entities.Equal( type, "misc_spotlight" ) ) {
		return "spotlight";
	}
	if ( academy && entities.Equal( type, "misc_model_beacon" ) ) {
		return "beacon";
	}
	if ( entities.Equal( type, "misc_laser_arm" ) ) {
		return "laser_arm";
	}
	if ( entities.Equal( type, "misc_model_welder" ) ) {
		return "welder";
	}
	return entities.Equal( type, "misc_ion_cannon" ) ? "ion_cannon" : NULL;
}

static bool WriteCampaignMachine( mapWriter_t &out, const mapSettings_t &settings, int i, const char *machine,
								  uint64_t &work ) {
	const entityView_t &entities	= *settings.entities;
	float				origin[ 3 ] = { };
	float				angles[ 3 ] = { };
	int					flags;
	bool				found;
	if ( !entities.Vector( i, "origin", origin, found ) || !SourceAngles( entities, i, angles ) ||
		 !ShooterFlags( entities, i, flags ) ) {
		return false;
	}
	out.Text( "{\n\"classname\" \"" );
	out.Text( machine );
	out.Text( "\"\n\"name\" \"q3_" );
	out.Text( machine );
	out.Text( "_" );
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n" );
	out.VectorKey( "origin", origin );
	out.VectorKey( "source_angles", angles );
	const char *const bindings[][ 2 ] = { { "classname", "source_classname" },
										  { "targetname", "source_targetname" },
										  { "script_targetname", "source_script_targetname" },
										  { "target", "source_target" },
										  { "target2", "source_target2" },
										  { "spawnscript", "source_spawnscript" } };
	for ( const char *const( &row )[ 2 ] : bindings ) {
		if ( !WriteTargetString( out, entities, i, row[ 0 ], row[ 1 ] ) ) {
			return false;
		}
	}
	if ( !WriteBehaviorNames( out, settings, i ) || !WriteEntitySpawn( out, settings, i ) ||
		 !WriteScriptParms( out, entities, i, 1 ) ) {
		return false;
	}
	const char *const keys[] = { "spawnflags", "inactive", "count",	 "speed",		 "dmg",			"wait",
								 "random",	   "delay",	   "health", "splashDamage", "splashRadius" };
	for ( const char *key : keys ) {
		if ( !WriteTargetString( out, entities, i, key, key ) ) {
			return false;
		}
	}
	if ( !strcmp( machine, "laser_arm" ) ) {
		if ( !WritePointAim( out, entities, i, "misc_camera", "laser_aim", work ) ) {
			return false;
		}
	} else {
		if ( !settings.campaignModelStem || !*settings.campaignModelStem || !settings.assetNamespace ||
			 !*settings.assetNamespace ) {
			return false;
		}
		if ( !strcmp( machine, "security_camera" ) ) {
			float wait = 0.5f;
			if ( !entities.Scalar( i, "wait", wait, found ) || !( wait >= 0.0f && wait <= 60.0f ) ||
				 !WriteTargetString( out, entities, i, "target3", "source_target3" ) ||
				 !WriteTargetString( out, entities, i, "target4", "source_target4" ) ||
				 !WriteTargetString( out, entities, i, "closetarget", "security_close_target" ) ||
				 !WritePointAim( out, entities, i, "info_null", "aim_origin", work ) ||
				 !WritePointAim( out, entities, i, "info_notnull", "aim_origin", work ) ) {
				return false;
			}
			// A train remains a live receiver. Only fixed markers can be folded into the aim point.
			out.VectorKey( "angles", angles );
			out.Text( "\"security_wait_ms\" \"" );
			out.Integer( int( wait * 1000.0f ) );
			out.Text( "\"\n" );
			TurretKey( out, settings, "model", "models/", "_security_camera_head", ".lwo" );
			TurretKey( out, settings, "snd_security_move", "sound/", "_security_camera", "" );
			if ( !out.SkillExclusions( flags >> 8 ) ) {
				return false;
			}
			out.Text( "}\n{\n\"classname\" \"func_static\"\n\"name\" \"q3_security_camera_base_" );
			out.Integer( i );
			out.Text( "\"\n\"noclipmodel\" \"1\"\n\"solid\" \"0\"\n" );
			TurretKey( out, settings, "model", "models/", "_security_camera_base", ".lwo" );
			origin[ 2 ] += 16.0f;
			out.VectorKey( "origin", origin );
			out.VectorKey( "angles", angles );
		} else if ( !strcmp( machine, "spotlight" ) ) {
			TurretKey( out, settings, "def_signal", "", "_spotlight", "_binding" );
			// Preserve live targets (particularly trains). Only bake a point for a
			// camera marker that the game module will not spawn.
			if ( !WritePointAim( out, entities, i, "misc_camera", "spot_aim", work ) ) {
				return false;
			}
		} else if ( !strcmp( machine, "beacon" ) ) {
			TurretKey( out, settings, "def_signal", "", "_beacon", "_binding" );
			if ( !WriteTargetString( out, entities, i, "forcevisible", "forcevisible" ) ) {
				return false;
			}
		} else if ( !strcmp( machine, "welder" ) ) {
			TurretKey( out, settings, "def_welder", "", "_welder", "_binding" );
			const char *const mover[] = { "mins", "maxs", "linear" };
			for ( const char *key : mover ) {
				if ( !WriteTargetString( out, entities, i, key, key ) ) {
					return false;
				}
			}
		} else {
			TurretKey( out, settings, "def_turret", "", "_ion_cannon", "_binding" );
		}
	}
	return out.SkillExclusions( flags >> 8 ) && out.Text( "}\n" );
}
