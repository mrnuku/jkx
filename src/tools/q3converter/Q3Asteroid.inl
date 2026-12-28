// Copyright (C) 2026 JKX
// OpenJK codemp/game/g_trigger.c registers this brush only in Academy MP.
// The field samples r.mins/maxs directly, not the linked entity's abs bounds.
static bool WriteAsteroidField( const bspView_t &bsp, mapWriter_t &out, const entityView_t &entities, int i ) {
	const entityString_t *brush = entities.Find( i, "model" );
	char				  name[ 32 ];
	int					  index;
	bspModel_t			  zone;
	if ( !brush || !entities.CopyString( *brush, name, sizeof( name ) ) || name[ 0 ] != '*' ||
		 !ModelIndex( name + 1, bsp.RecordCount( LUMP_MODELS ), index ) || !index || !bsp.ReadModel( index, zone ) ||
		 zone.brushCount <= 0 ) {
		return false;
	}
	float origin[ 3 ];
	float mins[ 3 ];
	float maxs[ 3 ];
	for ( int axis = 0; axis < 3; ++axis ) {
		// CMod_LoadSubmodels expands each brush model by a unit for clipping.
		origin[ axis ] = ( zone.minimum[ axis ] + zone.maximum[ axis ] ) * 0.5f;
		mins[ axis ]   = zone.minimum[ axis ] - 1.0f - origin[ axis ];
		maxs[ axis ]   = zone.maximum[ axis ] + 1.0f - origin[ axis ];
	}
	out.Text( "{\n\"classname\" \"asteroid_field\"\n\"name\" \"q3_asteroid_field_" );
	out.Integer( i );
	out.Text( "\"\n\"q3_source_entity\" \"" );
	out.Integer( i );
	out.Text( "\"\n" );
	out.VectorKey( "origin", origin );
	out.VectorKey( "mins", mins );
	out.VectorKey( "maxs", maxs );
	return WriteTargetString( out, entities, i, "target", "source_target" ) &&
		   WriteTargetString( out, entities, i, "count", "count" ) &&
		   WriteTargetString( out, entities, i, "speed", "speed" ) && out.Text( "}\n" );
}

static bool AsteroidTemplate( const entityView_t &entities, const mapScriptRunner_t &runner ) {
	const entityString_t *type = entities.Find( runner.sourceEntity, "classname" );
	if ( !type || !entities.Equal( *type, "func_rotating" ) || !runner.targetName[ 0 ] ) {
		return false;
	}
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const entityString_t *target = entities.Find( i, "target" );
		if ( target && entities.Equal( *target, runner.targetName ) ) {
			const entityString_t *field = entities.Find( i, "classname" );
			if ( field && entities.Equal( *field, "trigger_asteroid_field" ) ) {
				return true;
			}
		}
	}
	return false;
}

static bool WriteChunkKeys( mapWriter_t &out, const entityView_t &entities, int i ) {
	// G_ParseField aliases chunksize to mass. SP_func_breakable reads
	// radius again with default 1, replacing any numchunks assignment.
	return WriteTargetString( out, entities, i, "chunksize", "mass" ) &&
		   WriteTargetString( out, entities, i, "radius", "radius" ) &&
		   WriteTargetString( out, entities, i, "material", "material" ) &&
		   WriteTargetString( out, entities, i, "playfx", "playfx" );
}

static bool WriteAsteroidDef( mapWriter_t &out, const mapSettings_t &settings, const mapScriptRunner_t &runner,
							  bool editable, bool hasCollision, mapReport_t &report, mapReport_t &declarations ) {
	if ( !settings.asteroidDefs || !SafePath( settings.assetNamespace ) || !SafePath( settings.campaignModelStem ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	char	  name[ 512 ];
	const int index	 = runner.sourceEntity;
	const int length = idStr::snPrintf( name, sizeof( name ), "%s_%s_asteroid_%d", settings.assetNamespace,
										settings.campaignModelStem, index );
	if ( length <= 0 || length >= int( sizeof( name ) ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	// Copy physical keys only. A spawned rock never inherits the template's
	// targetname, callbacks or shader remap identity.
	mapWriter_t def( *settings.asteroidDefs, settings, declarations );
	def.Text( "entityDef " );
	def.Text( name );
	def.Text( " {\n\"inherit\" \"world_periodic\"" );
	WriteMoverModel( def, settings, runner, false, editable, hasCollision );
	def.Text( "\"\n\"solid\" \"1\"\n" );
	const char *const keys[][ 2 ] = { { "classname", "source_classname" },
									  { "spawnflags", "source_spawnflags" },
									  { "health", "health" },
									  { "dmg", "dmg" },
									  { "speed", "speed" },
									  { "model2scale", "model2scale" } };
	for ( const char *const( &key )[ 2 ] : keys ) {
		if ( !WriteTargetString( def, *settings.entities, index, key[ 0 ], key[ 1 ] ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
	}
	if ( !WriteChunkKeys( def, *settings.entities, index ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	// asteroid_field_think copies the secondary model, scale and death
	// effect but not the template's splash damage, script or target keys.
	if ( settings.volumeCues ) {
		for ( int i = 0; i < settings.volumeCues->Num( ); ++i ) {
			const mapVolumeCue_t &cue = ( *settings.volumeCues )[ i ];
			if ( cue.sourceEntity == index &&
				 ( !idStr::Icmp( cue.key, "model2" ) || !idStr::Icmp( cue.key, "def_chunks" ) ||
				   !idStr::Icmp( cue.key, "fx_break" ) ) ) {
				def.Text( "\"" );
				def.Text( cue.key );
				def.Text( "\" \"" );
				def.Text( cue.shader );
				def.Text( "\"\n" );
			}
		}
	}
	if ( !def.Text( "}\n" ) ) {
		report.error = declarations.error;
		return false;
	}
	return out.Text( "\"asteroid_def\" \"" ) && out.Text( name ) && out.Text( "\"\n" );
}
