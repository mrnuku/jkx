// Copyright (C) 2026 JKX
static bool WriteFlyby( mapWriter_t &out, const mapSettings_t &settings, int i, flybyKind_t kind ) {
	const entityView_t &entities	= *settings.entities;
	float				origin[ 3 ] = { };
	float				angles[ 3 ] = { };
	float				mins[ 3 ]	= { };
	float				maxs[ 3 ]	= { };
	int					flags;
	bool				found;
	if ( !settings.campaignModelStem || !*settings.campaignModelStem || !settings.assetNamespace ||
		 !*settings.assetNamespace || !entities.Vector( i, "origin", origin, found ) ||
		 !SourceAngles( entities, i, angles ) || !ShooterFlags( entities, i, flags ) ||
		 !entities.Vector( i, "mins", mins, found ) || !entities.Vector( i, "maxs", maxs, found ) ) {
		return false;
	}
	const bool escort = kind == FLYBY_ESCORT;
	out.Text( "{\n" );
	if ( escort ) {
		char index[ 16 ];
		idStr::snPrintf( index, sizeof( index ), "%d", i );
		TurretKey( out, settings, "classname", "", "_flight_", index );
	} else {
		out.Text( "\"classname\" \"flyby\"\n" );
	}
	out.Text( "\"name\" \"q3_flyby_" );
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n\"source_spawnflags\" \"" );
	out.Integer( flags );
	out.Text( "\"\n\"angle\" \"" );
	out.Scalar( angles[ 1 ] );
	out.Text( "\"\n" );
	out.VectorKey( "source_angles", angles );
	if ( !WriteScriptMoverPivot( out, settings, i, origin ) ) {
		return false;
	}

	// SP_misc_model_breakable defaults each missing side separately. Academy
	// substitutes a larger bomber hull before applying authored model scale.
	const bool bomber = kind == FLYBY_BOMBER;
	if ( bomber || ( !mins[ 0 ] && !mins[ 1 ] && !mins[ 2 ] ) ) {
		for ( float &value : mins ) {
			value = bomber ? -80 : -16;
		}
	}
	if ( bomber || ( !maxs[ 0 ] && !maxs[ 1 ] && !maxs[ 2 ] ) ) {
		for ( float &value : maxs ) {
			value = bomber ? 80 : 16;
		}
	}
	if ( settings.academyScene ) {
		float scale[ 3 ] = { };
		if ( !entities.Vector( i, "modelscale_vec", scale, found ) ) {
			return false;
		}
		if ( !found ) {
			float uniform = 0;
			if ( !entities.Scalar( i, "modelscale", uniform, found ) ) {
				return false;
			}
			found = uniform != 0;
			for ( float &value : scale ) {
				value = uniform;
			}
		}
		if ( found ) {
			const float bottom = mins[ 2 ];
			for ( int axis = 0; axis < 3; ++axis ) {
				mins[ axis ] *= scale[ axis ];
				maxs[ axis ] *= scale[ axis ];
			}
			origin[ 2 ] += bottom - mins[ 2 ];
			out.VectorKey( "source_modelscale", scale );
		}
	}
	out.VectorKey( "origin", origin );
	out.VectorKey( "mins", mins );
	out.VectorKey( "maxs", maxs );
	if ( escort ) {
		out.Text( "\"model\" \"models/map_objects/ships/x_wing.lwo\"\n" );
	} else {
		const char *stem = bomber ? "_bomber" : "_fighter";
		TurretKey( out, settings, "model", "models/", stem, ".lwo" );
		TurretKey( out, settings, "def_flyby", "", stem, "_binding" );
	}
	for ( const flightBinding_t &flight : FLIGHT_BINDINGS ) {
		if ( !escort && FlightReceiver( entities, i, settings.academyScene, kind, flight ) ) {
			// A single Outcast receiver can own more than one ROFF slot.
			char index[ 16 ];
			idStr::snPrintf( index, sizeof( index ), "%d", i );
			TurretKey( out, settings, "def_flight", "", "_flight_", index );
			break;
		}
	}
	const char *const bindings[][ 2 ] = {
		{ "classname", "source_classname" },   { "model", "source_model" },
		{ "targetname", "source_targetname" }, { "script_targetname", "source_script_targetname" },
		{ "target", "source_target" },		   { "target2", "source_target2" },
		{ "target3", "source_target3" },	   { "spawnscript", "source_spawnscript" },
		{ "painscript", "source_painscript" }, { "deathscript", "source_deathscript" } };
	for ( const char *const( &row )[ 2 ] : bindings ) {
		if ( !WriteTargetString( out, entities, i, row[ 0 ], row[ 1 ] ) ) {
			return false;
		}
	}
	const char *const keys[] = { "NPC_targetname", "paintarget", "health",	 "splashRadius", "splashDamage",
								 "count",		   "inactive",	 "material", "radius" };
	for ( const char *key : keys ) {
		if ( !WriteTargetString( out, entities, i, key, key ) ) {
			return false;
		}
	}
	if ( !entities.Find( i, "health" ) ) {
		out.Text( "\"health\" \"0\"\n" );
	}
	const int excluded = ( flags >> 8 ) & 7;
	if ( excluded ) {
		out.Text( "\"spawn_excluded_skills\" \"" );
		out.Integer( excluded );
		out.Text( "\"\n" );
	}
	return WriteWorldUseCallback( out, settings, i ) && out.SkillExclusions( excluded ) && out.Text( "}\n" );
}
