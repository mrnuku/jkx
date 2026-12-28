// Copyright (C) 2026 JKX
static bool WriteStation( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner ) {
	const int i = runner.sourceEntity;
	if ( !settings.entities || !settings.entities->Entity( i ) ) {
		return false;
	}
	const entityView_t &source = *settings.entities;
	out.Text( "{\n\"classname\" \"floor_station\"\n\"noclipmodel\" \"1\"\n\"name\" \"q3_floor_station_" );
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n\"source_class\" \"" );
	out.Text( runner.sourceModelClass );
	out.Text( "\"\n\"spawnflags\" \"" );
	out.Integer( runner.floorStationFlags );
	out.Text( "\"\n" );
	if ( runner.placedModel[ 0 ] ) {
		out.Text( "\"model\" \"" );
		out.Text( runner.placedModel );
		out.Text( "\"\n" );
	}
	out.VectorKey( "origin", runner.origin );
	// JK2 bakes orientation into its placed geometry.
	if ( settings.academyScene ) {
		out.VectorKey( "angles", runner.placedAngles );
	}
	out.VectorKey( "mins", runner.placedBounds[ 0 ] );
	out.VectorKey( "maxs", runner.placedBounds[ 1 ] );
	// Academy multiplayer distinguishes an absent count from explicit zero.
	const char *keys[][ 2 ] = { { "targetname", "source_targetname" },
								{ "script_targetname", "source_script_targetname" },
								{ "target", "source_target" },
								{ "count", "station_count" },
								{ "chargerate", "chargerate" },
								{ "nodrain", "nodrain" },
								{ "health", "health" },
								{ source.Find( i, "teamuser" ) ? "teamuser" : "alliedteam", "alliedTeam" } };
	for ( const char *const( &key )[ 2 ] : keys ) {
		if ( !WriteTargetString( out, source, i, key[ 0 ], key[ 1 ] ) ) {
			return false;
		}
	}
	if ( !settings.multiplayerArena && settings.academyScene && runner.sourceScript[ 0 ] ) {
		out.Text( "\"function\" \"jk3::icarus_runner_" );
		out.Integer( i );
		out.Text( "\"\n" );
	}
	const char *const cues[] = { "snd_station_run", "snd_station_done", "snd_station_empty" };
	for ( int j = 0; j < 3; ++j ) {
		if ( runner.doorSounds[ j ][ 0 ] ) {
			out.Text( "\"" );
			out.Text( cues[ j ] );
			out.Text( "\" \"" );
			out.Text( runner.doorSounds[ j ] );
			out.Text( "\"\n" );
		}
	}
	return WriteBehaviorNames( out, settings, i ) && out.SkillExclusions( runner.excludedSkills ) && out.Text( "}\n" );
}
