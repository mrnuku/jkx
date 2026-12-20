static bool WriteWorldUseCallback( mapWriter_t &out, const mapSettings_t &settings, int i ) {
	for ( int j = 0; j < settings.scriptRunnerCount; ++j ) {
		const mapScriptRunner_t &runner = settings.scriptRunners[ j ];
		if ( runner.sourceEntity == i && runner.worldTarget && runner.relayCallback ) {
			out.Text( settings.academyScene ? "\"function\" \"jk3::icarus_runner_" : "\"function\" \"icarus_runner_" );
			out.Integer( i );
			out.Text( "\"\n" );
			if ( !WriteCampaignNumericParms( out, runner ) ) {
				return false;
			}
			break;
		}
	}
	return true;
}

static bool ShooterPoint( const entityView_t &entities, const entityString_t &type, bool multiplayer ) {
	return entities.Equal( type, "info_notnull" ) || entities.Equal( type, "target_position" ) ||
		   entities.Equal( type, "target_location" ) || ( multiplayer && entities.Equal( type, "info_camp" ) );
}

static bool ShooterFlags( const entityView_t &entities, int i, int &flags ) {
	bool  found;
	float value = 0;
	if ( !entities.Scalar( i, "spawnflags", value, found ) || value < 0 || value >= 2147483648.0f ) {
		return false;
	}
	flags = int( value );
	return float( flags ) == value;
}

// misc_weapon_shooter_aim uses the first match. Keep a moving target live,
// but preserve the link-time position of markers discarded by the map import.
static bool WriteShooterAim( mapWriter_t &out, const entityView_t &entities, int shooter, bool multiplayer ) {
	const entityString_t *target = entities.Find( shooter, "target" );
	if ( !target || !target->length ) {
		return true;
	}
	char name[ 4096 ];
	if ( !entities.CopyString( *target, name, sizeof( name ) ) ) {
		return false;
	}
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *candidate = entities.Find( i, "targetname" );
		const entityString_t *type		= entities.Find( i, "classname" );
		if ( !candidate || !entities.Equal( *candidate, name ) || !type ) {
			continue;
		}
		bool found;
		if ( entities.Equal( *type, "info_null" ) ) {
			// SP_info_null keeps a non-light marker until AFTER the link
			// frame in SP. Both MP spawners free it immediately.
			int flags;
			if ( !ShooterFlags( entities, i, flags ) ) {
				return false;
			}
			if ( multiplayer || ( flags & 1 ) ) {
				continue;
			}
		} else if ( !ShooterPoint( entities, *type, multiplayer ) ) {
			return true;
		}
		float origin[ 3 ] = { };
		if ( !entities.Vector( i, "origin", origin, found ) ) {
			return false;
		}
		out.VectorKey( "aim_origin", origin );
		break;
	}
	return true;
}

static bool WriteShooters( mapWriter_t &out, const mapSettings_t &settings ) {
	if ( !settings.entities ||
		 !( settings.multiplayerArena || settings.jk2Campaign || settings.academyScene || settings.jk2TavionDuel ) ) {
		return true;
	}
	const entityView_t &entities = *settings.entities;
	const bool			mp		 = settings.multiplayerArena;
	idList<int>			blasters;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type ) {
			continue;
		}
		// SP_shooter_rocket and SP_shooter_grenade are empty in both games.
		const char *legacy = mp ? "shooter_blaster" : "shooter_plasma";
		const bool	weapon = settings.academyScene && entities.Equal( *type, "misc_weapon_shooter" );
		if ( !weapon && !entities.Equal( *type, legacy ) ) {
			continue;
		}
		bool  found;
		float origin[ 3 ] = { };
		float angles[ 3 ] = { };
		int	  flags;
		if ( !entities.Vector( i, "origin", origin, found ) || !entities.Vector( i, "angles", angles, found ) ||
			 ( !found && !entities.Scalar( i, "angle", angles[ 1 ], found ) ) || !ShooterFlags( entities, i, flags ) ) {
			return false;
		}
		out.Text( weapon ? "{\n\"classname\" \"weapon_shooter\"\n" : "{\n\"classname\" \"map_shooter\"\n" );
		out.Text( "\"name\" \"q3_shooter_" );
		out.Integer( i );
		out.Text( "\"\n\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n" );
		out.VectorKey( "origin", origin );
		out.VectorKey( weapon ? "angles" : "source_angles", angles );
		if ( !WriteTargetString( out, entities, i, "classname", weapon ? "source_classname" : "source_class" ) ||
			 !WriteTargetString( out, entities, i, "spawnflags", weapon ? "source_spawnflags" : "spawnflags" ) ||
			 !WriteTargetString( out, entities, i, "targetname", "source_targetname" ) ||
			 !WriteTargetString( out, entities, i, "script_targetname", "source_script_targetname" ) ||
			 !WriteTargetString( out, entities, i, "target", "source_target" ) ||
			 !WriteTargetString( out, entities, i, "random", "random" ) ||
			 ( !mp && !out.SkillExclusions( flags >> 8 ) ) ) {
			return false;
		}
		if ( weapon ) {
			// Raven reads wait as milliseconds here, unlike func_timer.
			if ( !WriteTargetString( out, entities, i, "weapon", "weapon" ) ||
				 !WriteTargetString( out, entities, i, "wait", "wait" ) ||
				 !WriteTargetString( out, entities, i, "delay", "delay" ) ||
				 !WriteTargetString( out, entities, i, "health", "health" ) ||
				 !WriteShooterAim( out, entities, i, mp ) ) {
				return false;
			}
		} else if ( mp ) {
			if ( entities.Find( i, "target" ) ) {
				blasters.Append( i );
			}
		} else if ( !WriteWorldUseCallback( out, settings, i ) ) {
			return false;
		}
		if ( !out.Text( "}\n" ) ) {
			return false;
		}
	}

	// InitShooter_Finish picks from *all* matching targets in MP. Emit
	// each point only once even when several blasters share a target group.
	for ( int i = 1; blasters.Num( ) && i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		const entityString_t *name = entities.Find( i, "targetname" );
		if ( !type || !name || !name->length || !ShooterPoint( entities, *type, mp ) ) {
			continue;
		}
		char text[ 4096 ];
		if ( !entities.CopyString( *name, text, sizeof( text ) ) ) {
			return false;
		}
		for ( int j = 0; j < blasters.Num( ); ++j ) {
			if ( !entities.Equal( *entities.Find( blasters[ j ], "target" ), text ) ) {
				continue;
			}
			out.Text( "{\n\"classname\" \"info_map_marker\"\n\"name\" \"q3_shooter_point_" );
			out.Integer( i );
			out.Text( "\"\n\"hide\" \"1\"\n\"solid\" \"0\"\n\"q3_source_entity\" \"" );
			out.Integer( i );
			out.Text( "\"\n" );
			if ( !WriteTargetString( out, entities, i, "origin", "origin" ) ||
				 !WriteTargetString( out, entities, i, "targetname", "source_targetname" ) || !out.Text( "}\n" ) ) {
				return false;
			}
			break;
		}
	}
	return true;
}
