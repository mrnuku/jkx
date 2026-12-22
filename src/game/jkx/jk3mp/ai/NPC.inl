#include "NPCSpawn.h"
#include "../../movement/HullClearance.inl"

static idCVar			g_npcspskill( "g_npcspskill", "0", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
									  "Academy multiplayer NPC difficulty", 0, 2 );
static const idEventDef EV_NPCBeginJK3MP( "<npcBeginJK3MP>" );

void jkxNPC::SpawnJK3MP( ) {
	// idAI::SpawnNetworkReplica already owns the client's model and clip.
	// Only the server creates the NPC's command state, never a player slot.
	if ( gameLocal.isClient ) {
		jkx::PrecacheNPCWeapons( spawnArgs, jkx::gameVariant_t::JK3MP );
		return;
	}
	// NPC_DefaultScriptFlags starts ordinary NPCs looking and chasing.
	spawnArgs.SetBool( "chaseEnemies", true );
	spawnArgs.SetBool( "look_for_enemies", true );
	combat.fl.ignoreEnemies = false;
	Hide( );
	firstThinkJK3MP = -1;
	PostEventMS( &EV_NPCBeginJK3MP, jkx::NPC_BEGIN_MS );
}

bool jkxNPC::SpotWouldTelefragJK3MP( ) {
	idEntity *touching[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( this, GetPhysics( )->GetAbsBounds( ), MASK_MONSTERSOLID,
														touching, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity		  *hit	= touching[ i ];
		const idClipModel *clip = hit->GetPhysics( )->GetClipModel( );
		const bool owner = ( clip && clip->GetOwner( ) == this ) || GetPhysics( )->GetClipModel( )->GetOwner( ) == hit;
		if ( jkx::NPCTelefragJK3MP( hit == this, hit->IsType( idPlayer::Type ) || hit->IsType( jkxNPC::Type ),
									( hit->GetPhysics( )->GetContents( ) & MASK_MONSTERSOLID ) != 0, owner ) ) {
			return true;
		}
	}
	return false;
}

void jkxNPC::Event_BeginJK3MP( ) {
	const int					  flags = spawnArgs.GetInt( "spawnflags" );
	const int					  wait	= spawnArgs.GetInt( "npc_wait_ms", "500" );
	const jkx::npcSpawnDecision_t result =
		jkx::NPCBeginJK3MP( flags, !( flags & 64 ) && SpotWouldTelefragJK3MP( ), wait );
	if ( result == jkx::npcSpawnDecision_t::Fail ) {
		PostEventMS( &EV_Remove, 100 );
		ActivateNamedTargets( spawnArgs.GetString( "source_target3" ), GetName( ), this );
		return;
	}
	if ( result == jkx::npcSpawnDecision_t::Retry ) {
		PostEventMS( &EV_NPCBeginJK3MP, Max( wait, 1 ) );
		return;
	}
	const char *kind = spawnArgs.GetString( "npc_class" );
	const bool	jedi =
		!idStr::Icmp( kind, "reborn" ) || !idStr::Icmp( kind, "shadowtrooper" ) || !idStr::Icmp( kind, "jedi" );
	const bool rancor = !idStr::Icmp( kind, "rancor" );
	fl.noknockback	  = rancor || !idStr::Icmp( kind, "wampa" );
	health = jkx::NPCInitialHealthJK3MP( spawnArgs.GetInt( "npc_map_health" ), spawnArgs.GetInt( "npc_profile_health" ),
										 g_npcspskill.GetInteger( ), jedi, rancor );
	if ( spawnArgs.GetInt( "showhealth" ) ) {
		spawnArgs.SetInt( "maxhealth", health );
	}
	spawnArgs.SetInt( "respawnTime", gameLocal.time );
	jkx::InitNPCLoadout( *this, jkx::gameVariant_t::JK3MP );
	jkx::PrecacheNPCWeapons( spawnArgs, jkx::gameVariant_t::JK3MP );
	if ( !spawnArgs.FindKey( "target_gravity" ) && !spawnArgs.GetBool( "custom_gravity" ) ) {
		GetPhysics( )->SetGravity( gameLocal.GetGravity( ) );
	}
	Show( );
	if ( flags & 64 ) {
		GetPhysics( )->SetContents( 0 );
		GetPhysics( )->SetClipMask( MASK_MONSTERSOLID & ~CONTENTS_BODY );
	}
	if ( jkx::CheckSpawnFloor( true, false, flags ) ) {
		idVec3 feet = GetPhysics( )->GetOrigin( );
		jkx::CheckInSolid( *this, feet, 24.0f, GetPhysics( )->GetBounds( ), GetPhysics( )->GetClipMask( ), true );
		SetOrigin( feet );
	}
	firstThinkJK3MP = gameLocal.time + jkx::NPC_BEGIN_MS + gameLocal.random.RandomInt( 101 );
	BecomeActive( TH_THINK );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_NPC_BEGIN entity=%d type=%s team=%d hp=%d firstThink=%d\n", entityNumber,
						  spawnArgs.GetString( "npc_type" ), team, health, firstThinkJK3MP );
	}
}

void jkxNPC::ThinkJK3MP( ) {
	if ( gameLocal.isClient || firstThinkJK3MP < 0 ) {
		return;
	}
	if ( gameLocal.time < firstThinkJK3MP ) {
		RunPhysics( );
		Present( );
		return;
	}
	// NPC_Think owns AI commands independently of the local player. The
	// native AI loop supplies movement, pose changes and death processing.
	if ( !aifl.dead && health > 0 && !IsHidden( ) && gameLocal.time >= nextSenseJK3MP ) {
		nextSenseJK3MP = gameLocal.time + jkx::NPC_BEGIN_MS;
		if ( !RunBehaviorJK3MP( ) ) {
			PerceptionJK3MP( );
			UpdateGoalJK3MP( );
		}
	}
	idAI::Think( );
}
