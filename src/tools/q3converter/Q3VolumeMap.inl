// Copyright (C) 2026 JKX
static bool SourceAngles( const entityView_t &entities, int i, float *angles ) {
	bool found;
	return entities.Vector( i, "angles", angles, found ) &&
		   ( found || entities.Scalar( i, "angle", angles[ 1 ], found ) );
}

static bool WriteEnvironmentTarget( mapWriter_t &out, const entityView_t &entities, int i, const char *type ) {
	float angles[ 3 ] = { };
	if ( !SourceAngles( entities, i, angles ) ) {
		return false;
	}
	out.VectorKey( "source_angles", angles );
	if ( !idStr::Icmp( type, "target_teleporter" ) ) {
		return true;
	}
	const bool	gravity = !idStr::Icmp( type, "target_gravity_change" );
	const char *field	= gravity ? "gravity" : "friction";
	if ( !gravity ) {
		// G_ParseField stores both aliases in health. The last spelling wins.
		for ( int j = 0; j < entities.Entity( i )->pairCount; ++j ) {
			const entityString_t &key = entities.Pair( i, j )->key;
			if ( entities.Equal( key, "friction" ) ) {
				field = "friction";
			} else if ( entities.Equal( key, "health" ) ) {
				field = "health";
			}
		}
	}
	float value = 0;
	bool  found;
	if ( !entities.Scalar( i, field, value, found ) ) {
		return false;
	}
	if ( gravity ) {
		out.Text( "\"gravity\" \"" );
		out.Scalar( value );
	} else {
		if ( value < -2147483648.0f || value >= 2147483648.0f ) {
			return false;
		}
		out.Text( "\"friction\" \"" );
		out.Integer( int( value ) );
	}
	return out.Text( "\"\n" );
}

static void WriteVolumeCues( mapWriter_t &out, const mapSettings_t &settings, int i ) {
	if ( !settings.volumeCues ) {
		return;
	}
	for ( int index = 0; index < settings.volumeCues->Num( ); ++index ) {
		const mapVolumeCue_t &binding = ( *settings.volumeCues )[ index ];
		if ( binding.sourceEntity == i ) {
			out.Text( "\"" );
			out.Text( binding.key );
			out.Text( "\" \"" );
			out.Text( binding.shader );
			out.Text( "\"\n" );
		}
	}
}

static void WriteSiegeSupport( mapWriter_t &out, const mapSettings_t &settings, int modelIndex ) {
	if ( modelIndex || !settings.multiplayerArena || !settings.academyScene || !settings.volumeCues ) {
		return;
	}
	for ( int i = 0; i < settings.volumeCues->Num( ); ++i ) {
		const mapVolumeCue_t &cue = ( *settings.volumeCues )[ i ];
		if ( !cue.sourceEntity &&
			 ( !idStr::Icmp( cue.key, "snd_med_healed" ) || !idStr::Icmp( cue.key, "snd_med_supplied" ) ||
			   !idStr::Icmp( cue.key, "def_ammo_all" ) || !idStr::Icmp( cue.key, "def_medpak_instant" ) ) ) {
			out.Text( "\"" );
			out.Text( cue.key );
			out.Text( "\" \"" );
			out.Text( cue.shader );
			out.Text( "\"\n" );
		}
	}
}

static bool WriteSiegeHealing( mapWriter_t &out, const mapSettings_t &settings, int i ) {
	if ( !settings.multiplayerArena || !settings.academyScene ) {
		return true;
	}
	const entityView_t	 &entities = *settings.entities;
	const entityString_t *name	   = entities.Find( i, "healingclass" );
	// TryHeal compares the full class name (including spaces) and uses
	// healingrate directly as a millisecond debounce.
	if ( name && name->length &&
		 ( !WriteTargetString( out, entities, i, "healingclass", "healingclass" ) ||
		   !WriteTargetString( out, entities, i, "healingrate", "healingrate" ) ) ) {
		return false;
	}
	// Breakable brushes can also have debris media without a healing class.
	WriteVolumeCues( out, settings, i );
	return true;
}

static bool WriteVolumeMarkers( mapWriter_t &out, const mapSettings_t &settings, const idList<int> &users,
								int shooters ) {
	const entityView_t &entities = *settings.entities;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		const entityString_t *name = entities.Find( i, "targetname" );
		const entityString_t *alias = entities.Find( i, "script_targetname" );
		if ( !type ) {
			continue;
		}
		const bool location = settings.multiplayerArena && entities.Equal( *type, "target_location" );
		if ( !location && ( !name || !name->length ) && ( !alias || !alias->length ) ) {
			continue;
		}
		const bool temporary = entities.Equal( *type, "info_null" ) || entities.Equal( *type, "func_group" );
		const bool point = ShooterPoint( entities, *type, settings.multiplayerArena );
		if ( !temporary && !point && !entities.Equal( *type, "misc_teleporter_dest" ) ) {
			continue;
		}
		int flags;
		if ( !ShooterFlags( entities, i, flags ) ) {
			return false;
		}
		// Academy discards light-only points before the link frame. Outcast
		// gives these the same grace period as any other campaign info_null.
		if ( temporary && ( settings.multiplayerArena || ( settings.academyScene && ( flags & 1 ) ) ) ) {
			continue;
		}
		bool emitted = false;
		for ( int j = 0; j < settings.scriptRunnerCount; ++j ) {
			const mapScriptRunner_t &runner = settings.scriptRunners[ j ];
			if ( runner.sourceEntity == i && runner.lookPoint ) {
				emitted = true;
				break;
			}
		}
		if ( emitted ) {
			continue;
		}
		char text[ 4096 ] = { };
		if ( name && !entities.CopyString( *name, text, sizeof( text ) ) ) {
			return false;
		}
		const char *prefix = NULL;
		for ( int j = 0; text[ 0 ] && j < users.Num( ); ++j ) {
			const entityString_t *target = entities.Find( users[ j ], "target" );
			if ( ( j < shooters && !point ) || !target || !entities.Equal( *target, text ) ) {
				continue;
			}
			prefix = j < shooters ? "q3_shooter_point_" : "q3_destination_";
			break;
		}
		if ( !location && entities.Equal( *type, "target_location" ) && !prefix ) {
			continue;
		}
		// A shared destination must have one live owner. Keep its unadjusted
		// position: the player origin conversion belongs to TeleportPlayer.
		float origin[ 3 ] = { };
		float angles[ 3 ] = { };
		bool  found;
		if ( !entities.Vector( i, "origin", origin, found ) || !SourceAngles( entities, i, angles ) ) {
			return false;
		}
		if ( location ) {
			// A named team location can also be a shooter or launch target.
			// Keep it in BSP order for ties and give both uses one origin.
			out.Text( "{\n\"classname\" \"team_location\"\n" );
			if ( !WriteTargetString( out, entities, i, "message", "message", settings.academyScene ) ||
				 !WriteTargetString( out, entities, i, "count", "count" ) ) {
				return false;
			}
			out.Text( "\"name\" \"q3_team_location_" );
		} else {
			out.Text( "{\n\"classname\" \"info_map_marker\"\n\"name\" \"" );
			out.Text( prefix ? prefix : "q3_origin_" );
		}
		out.Integer( i );
		out.Text( "\"\n\"hide\" \"1\"\n\"solid\" \"0\"\n\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n" );
		out.VectorKey( "origin", origin );
		out.VectorKey( "source_angles", angles );
		if ( !WriteTargetString( out, entities, i, "targetname", "source_targetname" ) ||
			 !WriteTargetString( out, entities, i, "script_targetname", "source_script_targetname" ) ||
			 !WriteTargetString( out, entities, i, "classname", "source_class" ) ||
			 !WriteTargetString( out, entities, i, "spawnflags", "spawnflags" ) ||
			 ( !settings.multiplayerArena && !out.SkillExclusions( flags >> 8 ) ) || !out.Text( "}\n" ) ) {
			return false;
		}
	}
	return true;
}

static bool WriteVolumes( const bspView_t &bsp, mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report,
						  idList<int> &markerUsers ) {
	const int			shooters = markerUsers.Num( );
	const entityView_t &entities = *settings.entities;
	const bool			mp		 = settings.multiplayerArena;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type ) {
			continue;
		}
		const bool point	= entities.Equal( *type, "target_push" );
		const bool push		= entities.Equal( *type, "trigger_push" );
		const bool teleport = entities.Equal( *type, "trigger_teleport" );
		const bool hurt		= entities.Equal( *type, "trigger_hurt" );
		// Academy SP registers trigger_space but never installs a touch callback.
		const bool space  = mp && settings.academyScene && entities.Equal( *type, "trigger_space" );
		const bool jump		= mp && settings.academyScene && entities.Equal( *type, "trigger_hyperspace" );
		const bool boundary = mp && settings.academyScene && entities.Equal( *type, "trigger_shipboundary" );
		if ( jump || boundary ) {
			const entityString_t *target = entities.Find( i, "target" );
			const entityString_t *exit	 = entities.Find( i, "target2" );
			bool				  present;
			float				  duration;
			if ( !target || !target->length || ( jump && ( !exit || !exit->length ) ) ||
				 ( boundary && ( !entities.Scalar( i, "traveltime", duration, present ) || !present || duration < 1 ||
								 duration >= 1073741824.0f ) ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
		}
		const bool strike = mp && settings.academyScene && entities.Equal( *type, "trigger_lightningstrike" );
		if ( ( point || push || teleport || entities.Equal( *type, "target_teleporter" ) ) &&
			 entities.Find( i, "target" ) ) {
			markerUsers.Append( i );
		}
		if ( !point && !push && !teleport && !hurt && !space && !strike && !jump && !boundary ) {
			continue;
		}
		int	  flags;
		float angles[ 3 ] = { };
		if ( !ShooterFlags( entities, i, flags ) || !SourceAngles( entities, i, angles ) ) {
			return false;
		}
		out.Text( "{\n\"classname\" \"" );
		out.Text( point				 ? "target_push"
				  : push			 ? "world_push"
				  : teleport		 ? "world_teleport"
				  : hurt			 ? "world_hurt"
				  : jump || boundary ? "world_flight"
				  : space			 ? "world_space"
									 : "world_lightning" );
		out.Text( point ? "\"\n\"name\" \"q3_push_" : "\"\n\"name\" \"q3_trigger_" );
		out.Integer( i );
		bool	   found;
		bspModel_t model = { };
		if ( point ) {
			float origin[ 3 ] = { };
			if ( !entities.Vector( i, "origin", origin, found ) ) {
				return false;
			}
			out.Text( "\"\n" );
			out.VectorKey( "origin", origin );
		} else {
			const entityString_t *brush = entities.Find( i, "model" );
			char				  name[ 32 ];
			int					  index;
			if ( !brush || !entities.CopyString( *brush, name, sizeof( name ) ) || name[ 0 ] != '*' ||
				 !ModelIndex( name + 1, bsp.RecordCount( LUMP_MODELS ), index ) || !index ||
				 !bsp.ReadModel( index, model ) || model.brushCount <= 0 ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
			out.Text( "\"\n\"model\" \"q3_trigger_" );
			out.Integer( i );
			out.Text( "\"\n\"brush_trigger\" \"1\"\n" );
		}
		out.Text( "\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n\"spawnflags\" \"" );
		out.Integer( flags );
		out.Text( "\"\n" );
		out.VectorKey( "source_angles", angles );
		const char *const keys[][ 2 ] = { { "classname", "source_class" },
										  { "targetname", "source_targetname" },
										  { "script_targetname", "source_script_targetname" },
										  { "target", "source_target" },
										  { "NPC_targetname", "npc_targetname" },
										  { "team", "source_team" },
										  { "noise", "source_noise" },
										  { "wait", "wait" },
										  { "delay", "delay" },
										  { "dmg", "dmg" },
										  { "speed", "speed" },
										  { "count", "count" },
										  { "random", "random" },
										  { "radius", "radius" } };
		for ( const char *const( &key )[ 2 ] : keys ) {
			if ( !WriteTargetString( out, entities, i, key[ 0 ], key[ 1 ] ) ) {
				return false;
			}
		}
		if ( !mp ) {
			out.Text( "\"spawn_excluded_skills\" \"" );
			out.Integer( ( flags >> 8 ) & 7 );
			out.Text( "\"\n" );
			if ( flags & 128 ) {
				out.Text( "\"inactive\" \"1\"\n" );
			}
			if ( !WriteWorldUseCallback( out, settings, i ) ) {
				return false;
			}
		} else if ( jump || boundary ) {
			if ( !WriteTargetString( out, entities, i, jump ? "target2" : "traveltime",
									 jump ? "source_target2" : "traveltime" ) ) {
				return false;
			}
		} else if ( hurt ) {
			if ( settings.academyScene && ( flags & 2 ) && !WriteWorldUseCallback( out, settings, i ) ) {
				return false;
			}
			float damage = 0;
			if ( !entities.Scalar( i, "dmg", damage, found ) ) {
				return false;
			}
			if ( damage == -1 ) {
				out.Text( "\"falling_to_death\" \"1\"\n" );
			}
		} else if ( strike ) {
			const entityString_t *effect = entities.Find( i, "lightningfx" );
			if ( !effect || !effect->length || !WriteTargetString( out, entities, i, "lightningfx", "lightningfx" ) ) {
				report.error = MAP_BAD_INPUT;
				return false;
			}
		}
		WriteVolumeCues( out, settings, i );
		if ( ( !point && !WriteCampaignBrushes( bsp, model, "textures/common/trigmulti", out, settings, report ) ) ||
			 !out.Text( "}\n" ) ) {
			return false;
		}
	}
	return WriteVolumeMarkers( out, settings, markerUsers, shooters );
}
