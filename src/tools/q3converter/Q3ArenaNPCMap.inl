// Copyright (C) 2026 JKX
static bool WriteArenaNPCs( mapWriter_t &out, const mapSettings_t &settings, mapReport_t &report ) {
	if ( !settings.academyScene || !settings.multiplayerArena || !settings.entities ) {
		return true;
	}
	const entityView_t &entities = *settings.entities;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const arenaNPC_t npc = ArenaNPCRole( entities, i );
		if ( !npc.role ) {
			continue;
		}
		float origin[ 3 ];
		float angles[ 3 ] = { };
		bool  found;
		if ( !settings.campaignModelStem || !settings.assetNamespace ||
			 !entities.Vector( i, "origin", origin, found ) || !found ||
			 !entities.Vector( i, "angles", angles, found ) ||
			 ( !found && !entities.Scalar( i, "angle", angles[ 1 ], found ) ) ) {
			return false;
		}
		out.Text( "{\n\"classname\" \"" );
		out.Text( settings.assetNamespace );
		out.Text( "_" );
		out.Text( settings.campaignModelStem );
		out.Text( "_npc_" );
		out.Text( npc.role );
		out.Text( "_spawner\"\n\"name\" \"q3_npc_" );
		out.Integer( i );
		out.Text( "\"\n\"q3_source_entity\" \"" );
		out.Integer( i );
		out.Text( "\"\n\"angle\" \"" );
		out.Scalar( angles[ 1 ] );
		out.Text( "\"\n" );
		out.VectorKey( "origin", origin );
		out.VectorKey( "npc_spawn_angles", angles );
		if ( npc.randomStudent ) {
			// Slot zero is the spawner's ordinary def_npc. Keep every other
			// dependency visible to native entity precaching before the draw.
			out.Text( "\"student_count\" \"" );
			out.Integer( arenaStudentCount );
			out.Text( "\"\n" );
			for ( int slot = 1; slot < arenaStudentCount; ++slot ) {
				out.Text( "\"def_student_" );
				out.Integer( slot );
				out.Text( "\" \"" );
				out.Text( settings.assetNamespace );
				out.Text( "_" );
				out.Text( settings.campaignModelStem );
				out.Text( "_npc_" );
				out.Text( campaignStudentRoles[ slot ] );
				out.Text( "\"\n" );
			}
		}
		if ( npc.randomSaber ) {
			out.Text( "\"cultist_prefix\" \"" );
			out.Text( settings.assetNamespace );
			out.Text( "_" );
			out.Text( settings.campaignModelStem );
			out.Text( "_npc_\"\n" );
		}
		if ( npc.alternate ) {
			out.Text( "\"def_npc_alt\" \"" );
			out.Text( settings.assetNamespace );
			out.Text( "_" );
			out.Text( settings.campaignModelStem );
			out.Text( "_npc_" );
			out.Text( npc.alternate );
			out.Text( "\"\n" );
		}
		const char *const keys[][ 2 ] = { { "classname", "source_classname" },
										  { "targetname", "source_targetname" },
										  { "script_targetname", "source_script_targetname" },
										  { "target", "source_target" },
										  { "npc_targetname", "npc_targetname" },
										  { "npc_target", "npc_target" },
										  { "npc_target2", "source_target2" },
										  { "target3", "source_target3" },
										  { "npc_target4", "source_target4" },
										  { "closetarget", "closetarget" },
										  { "paintarget", "paintarget" },
										  { "actor_use_function", "actor_use_function" },
										  { "actor_player_usable", "actor_player_usable" },
										  { "team", "npc_map_team" },
										  { "teamowner", "teamowner" },
										  { "teamnodmg", "teamnodmg" },
										  { "alliedteam", "alliedteam" },
										  { "showhealth", "showhealth" },
										  { "health", "npc_map_health" },
										  { "fullName", "fullName" },
										  { "spawnflags", "spawnflags" },
										  { "count", "count" },
										  { "wait", "wait" },
										  { "delay", "delay" } };
		for ( const char *const( &key )[ 2 ] : keys ) {
			if ( !WriteTargetString( out, entities, i, key[ 0 ], key[ 1 ] ) ) {
				return false;
			}
		}
		char script[ 512 ];
		if ( !WriteNPCBehaviorNames( out, settings, i ) ) {
			return false;
		}
		for ( const arenaCallback_t &slot : arenaCallbacks ) {
			if ( !ArenaNPCScript( entities, i, script, slot.field ) ) {
				return false;
			}
			if ( script[ 0 ] ) {
				out.Text( "\"" );
				out.Text( slot.binding );
				out.Text( "\" \"jk3::icarus_" );
				out.Text( slot.role );
				out.Text( "_" );
				out.Integer( i );
				out.Text( "\"\n" );
			} else if ( !WriteTargetString( out, entities, i, slot.field, slot.binding ) ) {
				return false;
			}
		}
		// A later AFFECT can read parameters even when the child has no
		// initial behavior. Keep sparse slots independent of callback imports.
		for ( int slot = 1; slot <= 16; ++slot ) {
			char key[ 24 ];
			idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
			if ( !WriteTargetString( out, entities, i, key + 7, key, false ) ) {
				return false;
			}
		}
		out.Text( "}\n" );
	}
	return report.error == MAP_OK;
}
