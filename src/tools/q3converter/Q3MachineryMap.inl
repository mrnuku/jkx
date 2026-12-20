static const char *CampaignMachine( const entityView_t &entities, const entityString_t &type, bool academy ) {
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
		if ( !strcmp( machine, "spotlight" ) ) {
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
