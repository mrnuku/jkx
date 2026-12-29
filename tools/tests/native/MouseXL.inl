// Copyright (C) 2026 JKX
#include "src/game/jkx/script/Behavior.h"

static bool MouseXL( ) {
	// Academy uses both a direct pain order (Vjun) and a script
	// (Hoth). Keep the route parameter on the activated actor in either case.
	const char			  text[] = R"map(
{ classname worldspawn }
{ classname info_player_start origin "0 0 24" }
{ classname NPC_Droid_Mouse targetname gate origin "64 0 24" parm1 route spawnscript "common/nav_goto" painscript BS_WANDER }
)map";
	idList<unsigned char> bytes	 = EntityFixture( text, sizeof( text ) );
	bspView_t			  bsp;
	entityView_t		  entities;
	if ( !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) || !entities.Open( bsp ) ) {
		return false;
	}
	const entityString_t *type = entities.Find( 2, "classname" );
	const char			 *role = type ? AcademySpecialist( entities, 2, *type, false ).role : NULL;
	if ( !role || !ArenaDroidMatches( role, "mouse" ) ) {
		return false;
	}
	mapScriptRunner_t actor = { };
	actor.sourceEntity		= 2;
	actor.actorSpawnCombat	= true;
	actor.origin[ 0 ]		= 64;
	actor.origin[ 2 ]		= 24;
	memcpy( actor.targetName, "gate", sizeof( "gate" ) );
	memcpy( actor.actorSpawnDef, "academy_mouse", sizeof( "academy_mouse" ) );
	if ( !actor.AddBehavior( "spawn_function", "jk3::icarus_spawn_2" ) ||
		 !actor.AddBehavior( "actor_pain_function", "BS_WANDER" ) ) {
		return false;
	}
	mapStart_t	  start = { 1, { 0, 0, 24 }, { 1, 0, 0, 0, 1, 0, 0, 0, 1 } };
	mapSettings_t settings;
	settings.entities		   = &entities;
	settings.starts			   = &start;
	settings.startCount		   = 1;
	settings.academyScene	   = true;
	settings.campaignModelStem = "fixture";
	settings.assetNamespace	   = "jk3";
	settings.scriptRunners	   = &actor;
	settings.scriptRunnerCount = 1;
	mapReport_t report;
	testFile_t	map;
	if ( !WriteMap( bsp, 0, map, settings, report ) ) {
		return false;
	}
	map.bytes.Append( 0 );
	const char *out	 = reinterpret_cast<const char *>( map.bytes.Ptr( ) );
	const char *pain = actor.Behavior( "actor_pain_function", "" );
	return strstr( out, "\"classname\" \"combat_actor_spawner\"" ) && strstr( out, "\"source_targetname\" \"gate\"" ) &&
		   strstr( out, "\"source_origin\" \"64 0 24\"\n\"origin\" \"64 0 24\"\n\"actor_z_offset\" \"-24\"" ) &&
		   strstr( out, "\"source_parm1\" \"route\"" ) && strstr( out, "\"actor_pain_function\" \"BS_WANDER\"" ) &&
		   strstr( out, "\"spawn_function\" \"jk3::icarus_spawn_2\"" ) &&
		   jkx::BehaviorOrderIndex( pain, true, false ) == 10 && jkx::BehaviorOrderIndex( pain, false, false ) == 10 &&
		   !jkx::BehaviorOrderIndex( "jk3::icarus_pain_2", true, false );
}
