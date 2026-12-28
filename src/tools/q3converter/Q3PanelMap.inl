// Copyright (C) 2026 JKX
static bool WritePanelTurrets( mapWriter_t &out, const mapSettings_t &settings ) {
	if ( !settings.entities || settings.multiplayerArena ||
		 !( settings.jk2Campaign || settings.academyScene || settings.jk2TavionDuel ) ) {
		return true;
	}
	const entityView_t &entities = *settings.entities;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *type = entities.Find( i, "classname" );
		if ( !type || !entities.Equal( *type, "misc_panel_turret" ) ) {
			continue;
		}
		bool  found;
		int	  flags;
		float origin[ 3 ] = { };
		float angles[ 3 ] = { };
		if ( !settings.campaignModelStem || !*settings.campaignModelStem || !settings.assetNamespace ||
			 !entities.Vector( i, "origin", origin, found ) || !entities.Vector( i, "angles", angles, found ) ||
			 ( !found && !entities.Scalar( i, "angle", angles[ 1 ], found ) ) || !ShooterFlags( entities, i, flags ) ) {
			return false;
		}
		out.Text( "{\n\"classname\" \"panel_turret\"\n\"name\" \"q3_panel_turret_" );
		out.Integer( i );
		out.Text( "\"\n\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n" );
		out.VectorKey( "origin", origin );
		out.VectorKey( "source_angles", angles );
		if ( !WriteTargetString( out, entities, i, "targetname", "source_targetname" ) ||
			 !WriteTargetString( out, entities, i, "script_targetname", "source_script_targetname" ) ||
			 !WriteTargetString( out, entities, i, "target", "source_target" ) ||
			 !WriteTargetString( out, entities, i, "target2", "source_target2" ) ||
			 !WriteTargetString( out, entities, i, "target3", "source_target3" ) ||
			 !out.SkillExclusions( flags >> 8 ) ) {
			return false;
		}
		// The panel reads delay in milliseconds. SP_misc_panel_turret
		// only reads the health key for destructible guns.
		const char *const keys[] = { "spawnflags", "radius", "random", "speed", "damage", "delay" };
		for ( const char *key : keys ) {
			if ( !WriteTargetString( out, entities, i, key, key ) ) {
				return false;
			}
		}
		if ( ( flags & 1 ) && !WriteTargetString( out, entities, i, "health", "health" ) ) {
			return false;
		}
		const char *const media[][ 3 ] = { { "model", "models/", ".lwo" },
										   { "snd_panel_on", "sound/", "_on" },
										   { "snd_panel_fire", "sound/", "_fire" },
										   { "fx_panel_flash", "effects/", ".fx" },
										   { "mtr_panel_crosshair", "", "_crosshair" },
										   { "mtr_panel_overlay", "", "_overlay" },
										   { "mtr_panel_health", "", "_health" },
										   { "def_panel_bolt", "", "_bolt" } };
		for ( const char *const( &row )[ 3 ] : media ) {
			const bool bolt = !idStr::Icmp( row[ 0 ], "def_panel_bolt" );
			if ( ( !settings.academyScene && bolt ) ||
				 ( settings.academyScene && !idStr::Icmp( row[ 0 ], "mtr_panel_health" ) ) ) {
				continue;
			}
			out.Text( "\"" );
			out.Text( row[ 0 ] );
			out.Text( "\" \"" );
			out.Text( row[ 1 ] );
			out.Text( settings.assetNamespace );
			out.Text( bolt ? "_" : "/" );
			out.Text( settings.campaignModelStem );
			out.Text( "_panel" );
			out.Text( row[ 2 ] );
			out.Text( "\"\n" );
		}
		if ( !out.Text( "}\n" ) ) {
			return false;
		}
	}
	return true;
}
