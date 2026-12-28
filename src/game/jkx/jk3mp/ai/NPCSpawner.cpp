// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../jk3/ai/Cultist.h"
#include "../../ai/FullName.h"
#include "NPCSpawner.h"
#include "NPCSpawn.h"

static const idEventDef EV_NPCCreate( "<npcCreateJK3MP>" );

CLASS_DECLARATION( idEntity, jkxNPCSpawner )
EVENT( EV_Activate, jkxNPCSpawner::Event_Use )
EVENT( EV_NPCCreate, jkxNPCSpawner::Event_Create )
END_CLASS

void jkxNPCSpawner::Spawn( ) {
	GetPhysics( )->SetContents( 0 );
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ||
		 !cvarSystem->GetCVarBool( "g_allowNPC" ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	jkx::InitSpawnerFullName( spawnArgs );
	// OpenJK SP_NPC_Jedi chooses once, without the campaign's reroll
	// against Jaden's appearance. Triggered respawns retain that choice.
	const int students = spawnArgs.GetInt( "student_count" );
	if ( students == 12 ) {
		const int slot = gameLocal.random.RandomInt( students );
		if ( slot ) {
			spawnArgs.Set( "def_npc", spawnArgs.GetString( va( "def_student_%d", slot ) ) );
		}
	}
	// Draw once at spawner initialization, before blocked attempts or repeat uses.
	const char *prefix = spawnArgs.GetString( "cultist_prefix" );
	if ( *prefix ) {
		const int style = gameLocal.random.RandomInt( 3 );
		const int flags = jkx::CultistFlags( style, gameLocal.random.RandomInt( 2 ) );
		spawnArgs.Set( "def_npc", va( "%s%s", prefix, jkx::CultistSaberProfile( flags, false ) ) );
		spawnArgs.SetInt( "spawnflags", flags );
	}
	// SP_NPC_Stormtrooper chooses once, before SP_NPC_spawner. Repeated
	// triggers and blocked-spawn retries keep the same NPC_type.
	const char *alternate = spawnArgs.GetString( "def_npc_alt" );
	if ( *alternate && !gameLocal.random.RandomInt( 2 ) ) {
		spawnArgs.Set( "def_npc", alternate );
	}
	if ( !idStr::Icmp( spawnArgs.GetString( "source_classname" ), "NPC_StormtrooperOfficer" ) ) {
		spawnArgs.SetInt( "spawnflags", spawnArgs.GetInt( "spawnflags" ) | 1 );
	}
	// SET_COUNT and SET_WAIT write the live fields. Only the map values
	// are defaulted and converted from seconds by SP_NPC_spawner.
	spawnArgs.SetInt( "count", jkx::NPCSpawnCountJK3MP( spawnArgs.GetInt( "count" ) ) );
	spawnArgs.SetInt( "wait", jkx::NPCSpawnWaitJK3MP( spawnArgs.GetFloat( "wait" ) ) );
	if ( spawnArgs.FindKey( "npc_spawn_angles" ) ) {
		SetAngles( spawnArgs.GetAngles( "npc_spawn_angles" ) );
	}
	// SET_TARGETNAME changes lookup, not the use function assigned at spawn.
	triggered = *spawnArgs.GetString( "source_targetname" ) != 0;
	if ( !triggered ) {
		PostEventMS( &EV_NPCCreate, jkx::NPC_AUTO_SPAWN_MS );
	}
}

void jkxNPCSpawner::Event_Use( idEntity *activator ) {
	if ( exhausted || !triggered ) {
		return;
	}
	CancelEvents( &EV_NPCCreate );
	const float delay = spawnArgs.GetFloat( "delay" );
	if ( delay > 0 ) {
		PostEventMS( &EV_NPCCreate, SEC2MS( delay ) );
	} else {
		Event_Create( );
	}
}

bool jkxNPCSpawner::SeenByPlayerZero( ) {
	// NPC_ShySpawn deliberately retains Raven's client zero check.
	idPlayer *viewer = gameLocal.GetClientByNum( 0 );
	if ( !viewer || viewer->GetInstance( ) != GetInstance( ) ) {
		return false;
	}
	const idVec3 point = GetPhysics( )->GetOrigin( );
	const idVec3 delta = point - viewer->GetPhysics( )->GetOrigin( );
	if ( delta.LengthSqr( ) <= 128.0f * 128.0f ) {
		return true;
	}
	idAngles offset = delta.ToAngles( ) - viewer->viewAngles;
	offset.Normalize180( );
	if ( idMath::Fabs( offset.yaw ) > 80 || idMath::Fabs( offset.pitch ) > 64 ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, viewer->GetEyePosition( ), point, MASK_OPAQUE, viewer );
	return trace.fraction == 1;
}

void jkxNPCSpawner::Event_Create( ) {
	// A scripted removal supersedes delayed and shy spawn attempts.
	if ( exhausted || EventIsPosted( &EV_Remove ) ) {
		return;
	}
	const int flags = spawnArgs.GetInt( "spawnflags" );
	if ( triggered && ( flags & 2048 ) && SeenByPlayerZero( ) ) {
		PostEventMS( &EV_NPCCreate, 1000 );
		return;
	}
	// NPC_Spawn_Do consumes a spawn before allocating the child. Automatic
	// spawners never acquire a use function, regardless of their count.
	const int remaining = jkx::NPCRemainingJK3MP( triggered, spawnArgs.GetInt( "count" ) );
	spawnArgs.SetInt( "count", remaining );
	exhausted	  = remaining == 0;
	idVec3 origin = GetPhysics( )->GetOrigin( );
	// The spawner has zero bounds. NPC_ParseParms assigns the child
	// hull later and NPC_Begin lifts embedded feet with G_CheckInSolid.
	if ( flags & 16 ) {
		trace_t drop;
		gameLocal.TracePoint( this, drop, origin, idVec3( origin.x, origin.y, MIN_WORLD_COORD ), MASK_MONSTERSOLID,
							  this );
		if ( drop.fraction > 0 && drop.fraction < 1 ) {
			origin = drop.endpos;
		}
	}
	origin.z -= 24.0f;
	idDict args;
	args.SetVector( "origin", origin );
	// NPC_Spawn_Do copies the current angles, including a scripted turn.
	const idAngles angles = GetPhysics( )->GetAxis( ).ToAngles( );
	args.SetFloat( "angle", angles.yaw );
	args.SetAngles( "npc_spawn_angles", angles );
	args.SetInt( "instance", GetInstance( ) );
	args.SetInt( "spawnflags", flags );
	args.SetInt( "npc_wait_ms", spawnArgs.GetInt( "wait" ) );
	args.SetInt( "npc_map_health", spawnArgs.GetInt( "npc_map_health" ) );
	jkx::CopySpawnerFullName( args, spawnArgs, gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_npc" ), false ) );
	args.Set( "source_targetname", spawnArgs.GetString( "npc_targetname" ) );
	args.Set( "source_script_targetname", spawnArgs.GetString( "npc_targetname" ) );
	const char *close = spawnArgs.GetString( "closetarget" );
	args.Set( "source_target", exhausted && *close ? close : spawnArgs.GetString( "npc_target" ) );
	// NPC_Spawn_Do transfers healing metadata only to vehicles.
	const char *keys[] = {
		"delayed_function",	  "actor_use_function",	 "attack_function",		"victory_function", "anger_function",
		"blocked_function",	  "death_function",		 "ffire_function",		"ffdeath_function", "lostenemyscript",
		"mindtrick_function", "actor_player_usable", "paintarget",			"source_target2",	"source_target3",
		"source_target4",	  "teamowner",			 "teamnodmg",			"alliedTeam",		"npc_map_team",
		"showhealth",		  "spawnscript",		 "actor_pain_function", "fleescript",		"awakescript" };
	for ( const char *key : keys ) {
		if ( spawnArgs.FindKey( key ) ) {
			args.Set( key, spawnArgs.GetString( key ) );
		}
	}
	// NPC_Spawn_Do transfers the behavior set, including the authored
	// spelling read by a later GET, independently of the linked function.
	for ( const idKeyValue *entry = spawnArgs.MatchPrefix( "scriptName_SET_" ); entry;
		  entry					  = spawnArgs.MatchPrefix( "scriptName_SET_", entry ) ) {
		args.Set( entry->GetKey( ), entry->GetValue( ) );
	}
	for ( const idKeyValue *entry = spawnArgs.MatchPrefix( "source_parm" ); entry;
		  entry					  = spawnArgs.MatchPrefix( "source_parm", entry ) ) {
		args.Set( entry->GetKey( ), entry->GetValue( ) );
	}
	const int side =
		jkx::NPCTeamJK3MP( *args.GetString( "npc_map_team" ) != 0, args.GetInt( "npc_map_team" ),
						   args.GetInt( "teamowner" ), args.GetInt( "alliedTeam" ), args.GetInt( "teamnodmg" ) );
	if ( side == 1 || side == 2 ) {
		args.SetInt( "team", side == 1 ? TEAM_MARINE : TEAM_STROGG );
	}
	if ( !gameLocal.SpawnEntityDef( spawnArgs.GetString( "def_npc" ), &args ) ) {
		gameLocal.Warning( "Could not spawn NPC for %s", GetName( ) );
		return;
	}
	if ( exhausted ) {
		PostEventMS( &EV_Remove, 0 );
		ActivateNamedTargets( spawnArgs.GetString( "source_target" ), GetName( ), this );
	}
}
