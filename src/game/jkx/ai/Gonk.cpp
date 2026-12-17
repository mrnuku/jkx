#include "../../Game_local.h"
#include "Gonk.h"

// Copyright (C) 2026 DarkMatter Productions


// Raven JK2 NPC_Begin and Add_Batteries use a separate equipment charge pool.
static const int GONK_BATTERY_CAPACITY = 2500;


CLASS_DECLARATION( jkxGroundDroid, jkxGonk )
EVENT( EV_Activate, jkxGonk::Event_Use )
END_CLASS

void jkxGonk::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK2 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int reserves[] = { 2000, 1875, 1250 };
	const int skill		 = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	spawnArgs.SetInt( "battery_charge", reserves[ skill ] );
	fl.usable				= true;
	fl.notarget				= true;
	combat.fl.ignoreEnemies = true;
	allowJointMod			= false;
	allowEyeFocus			= false;
}

void jkxGonk::OnDeath( ) {
	idAI::OnDeath( );
	fl.usable = false;
	GetPhysics( )->SetContents( 0 );
	StopSound( SND_CHANNEL_VOICE, false );
	const idVec3 center = GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 19 );
	gameLocal.PlayEffect( spawnArgs, "fx_gonk_death", center, GetPhysics( )->GetAxis( ) );
	int soundLength = 0;
	StartSound( "snd_gonk_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	Hide( );
	PostEventMS( &EV_Remove, Max( 1000, soundLength ) );
}

void jkxGonk::Event_Use( idEntity *activator ) {
	if ( health <= 0 || spawnArgs.GetBool( "inactive" ) ) {
		return;
	}
	idPlayer  *player	 = gameLocal.GetLocalPlayer( );
	const bool playerUse = player && player == activator && player->health > 0;
	if ( playerUse ) {
		TransferCharge( *player );
	}
	const bool scripted = spawnArgs.GetString( "actor_use_function" )[ 0 ] != '\0';
	if ( playerUse && gameLocal.time < spawnArgs.GetInt( "blockedSpeechDebounceTime" ) ) {
		return;
	}
	if ( scripted ) {
		Activate( activator );
		return;
	}
	if ( !playerUse || enemy.ent || spawnArgs.GetBool( "no_response" ) ) {
		return;
	}
	const int			  index	  = GetSoundEmitter( );
	const idSoundEmitter *emitter = index > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) : NULL;
	if ( emitter && emitter->CurrentlyPlaying( SND_CHANNEL_VOICE ) ) {
		return;
	}
	if ( !gameLocal.random.RandomInt( 2 ) && !lookTarget && ( !focusEntity || focusTime <= gameLocal.time ) ) {
		LookAtEntity( player, 1.0f + gameLocal.random.RandomInt( 2001 ) * 0.001f );
	}
	if ( StartSound( "snd_chatter", SND_CHANNEL_ANY, 0, false, NULL ) && DebugActions( ) ) {
		gameLocal.Printf( "GONK_USE_RESPONSE actor=%s\n", GetName( ) );
	}
}

void jkxGonk::TransferCharge( idPlayer &player ) {
	const int charge  = player.spawnArgs.GetInt( "battery_charge", "2500" );
	const int reserve = spawnArgs.GetInt( "battery_charge" );
	if ( charge < 0 || charge > GONK_BATTERY_CAPACITY || reserve < 0 || reserve > GONK_BATTERY_CAPACITY ) {
		gameLocal.Warning( "JKX: invalid equipment charge on Gonk '%s'", GetName( ) );
		return;
	}
	// Raven's NPC_Use leaves surplus charge on the Gonk so the player can come back
	// after spending more battery power.
	const int amount = Min( reserve, GONK_BATTERY_CAPACITY - charge );
	if ( amount == 0 ) {
		return;
	}
	const idSoundShader *cue = declManager->FindSound( spawnArgs.GetString( "snd_charge" ), false );
	if ( cue == NULL || cue->GetState( ) == DS_DEFAULTED ) {
		gameLocal.Warning( "JKX: missing Gonk charging cue on '%s'", GetName( ) );
		return;
	}
	player.spawnArgs.SetInt( "battery_charge", charge + amount );
	player.spawnArgs.SetInt( "battery_charge_until", gameLocal.time + 3000 );
	spawnArgs.SetInt( "battery_charge", reserve - amount );
	player.StartSoundShader( cue, SND_CHANNEL_ITEM, 0, false, NULL );
	gameLocal.Printf( "JKX_GONK_TRANSFER actor=%s amount=%d player=%d reserve=%d\n", GetName( ), amount,
					  charge + amount, reserve - amount );
}
