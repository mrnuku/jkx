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
		const char *const callbacks[][ 3 ] = { { "usescript", "actor_use_function", "jk3::icarus_npc_use_" },
											   { "delayscript", "delayed_function", "jk3::icarus_npc_delayed_" } };
		for ( const char *const( &callback )[ 3 ] : callbacks ) {
			if ( !ArenaNPCScript( entities, i, script, callback[ 0 ] ) ) {
				return false;
			}
			if ( script[ 0 ] ) {
				out.Text( "\"" );
				out.Text( callback[ 1 ] );
				out.Text( "\" \"" );
				out.Text( callback[ 2 ] );
				out.Integer( i );
				out.Text( "\"\n" );
			} else if ( !WriteTargetString( out, entities, i, callback[ 0 ], callback[ 1 ] ) ) {
				return false;
			}
		}
		if ( !ArenaNPCScript( entities, i, script, "attackscript" ) ) {
			return false;
		}
		const bool attack = script[ 0 ] != 0;
		if ( attack ) {
			out.Text( "\"attack_function\" \"jk3::icarus_npc_attack_" );
			out.Integer( i );
			out.Text( "\"\n" );
		}
		if ( !attack && !WriteTargetString( out, entities, i, "attackscript", "attack_function" ) ) {
			return false;
		}
		if ( !ArenaNPCScript( entities, i, script, "victoryscript" ) ) {
			return false;
		}
		const bool victory = script[ 0 ] != 0;
		if ( victory ) {
			out.Text( "\"victory_function\" \"jk3::icarus_npc_victory_" );
			out.Integer( i );
			out.Text( "\"\n" );
		}
		if ( !victory && !WriteTargetString( out, entities, i, "victoryscript", "victory_function" ) ) {
			return false;
		}
		if ( !ArenaNPCScript( entities, i, script, "painscript" ) ) {
			return false;
		}
		const bool pain = script[ 0 ] != 0;
		if ( pain ) {
			out.Text( "\"actor_pain_function\" \"jk3::icarus_npc_pain_" );
			out.Integer( i );
			out.Text( "\"\n" );
		}
		if ( !pain && !WriteTargetString( out, entities, i, "painscript", "actor_pain_function" ) ) {
			return false;
		}
		if ( !ArenaNPCScript( entities, i, script, "awakescript" ) ) {
			return false;
		}
		const bool awake = script[ 0 ] != 0;
		if ( awake ) {
			out.Text( "\"awakescript\" \"jk3::icarus_npc_awake_" );
			out.Integer( i );
			out.Text( "\"\n" );
		}
		if ( !awake && !WriteTargetString( out, entities, i, "awakescript", "awakescript" ) ) {
			return false;
		}
		if ( !ArenaNPCScript( entities, i, script, "fleescript" ) ) {
			return false;
		}
		const bool flee = script[ 0 ] != 0;
		if ( flee ) {
			out.Text( "\"fleescript\" \"jk3::icarus_npc_flee_" );
			out.Integer( i );
			out.Text( "\"\n" );
		}
		if ( !flee && !WriteTargetString( out, entities, i, "fleescript", "fleescript" ) ) {
			return false;
		}
		if ( !ArenaNPCScript( entities, i, script ) ) {
			return false;
		}
		if ( script[ 0 ] ) {
			out.Text( "\"spawnscript\" \"jk3::icarus_npc_spawn_" );
			out.Integer( i );
			out.Text( "\"\n" );
		} else if ( !WriteTargetString( out, entities, i, "spawnscript", "spawnscript" ) ) {
			return false;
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
