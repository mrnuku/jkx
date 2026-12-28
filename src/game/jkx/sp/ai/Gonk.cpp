// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "Gonk.h"
#include "../../ai/DroidDeath.h"
#include "../Inventory.h"
#include "../../weapon/SaberBlade.h"

CLASS_DECLARATION( jkxGroundDroid, jkxGonk )
EVENT( EV_Activate, jkxGonk::Event_Use )
END_CLASS

void jkxGonk::Spawn( ) {
	if ( gameLocal.world == NULL ||
		 jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	// Both campaigns keep this donor pool separate from the player's batteries.
	spawnArgs.SetInt( "battery_charge", jkx::GonkReserve( g_skill.GetInteger( ) ) );
	spawnArgs.Set( "npc_class", "gonk" );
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
	const idVec3 center = jkx::OutcastActorOrigin( *this ) + idVec3( 0, 0, jkx::DroidDeathOffset( true ) );
	// DeathFX starts the Gonk's own voice before the medium explosion.
	int soundLength = 0;
	StartSound( "snd_gonk_death", SND_CHANNEL_ANY, 0, false, &soundLength );
	gameLocal.PlayEffect( spawnArgs, "fx_gonk_death", center, idVec3( 0, 0, 1 ).ToMat3( ) );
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
	if ( scripted || ( playerUse && !enemy.ent ) ) {
		UseResponse( activator, scripted );
	}
}

void jkxGonk::TransferCharge( idPlayer &player ) {
	const int charge  = player.spawnArgs.GetInt( "battery_charge", "2500" );
	int		  reserve = spawnArgs.GetInt( "battery_charge" );
	if ( charge < 0 || charge > jkx::MAX_BATTERIES || reserve < 0 || reserve > jkx::MAX_BATTERIES ) {
		gameLocal.Warning( "JKX: invalid equipment charge on Gonk '%s'", GetName( ) );
		return;
	}
	const int initialReserve = reserve;
	if ( !player.AddBatteries( reserve ) ) {
		return;
	}
	const int amount = initialReserve - reserve;
	spawnArgs.SetInt( "battery_charge", reserve );
	const idSoundShader *cue = declManager->FindSound( spawnArgs.GetString( "snd_charge" ), false );
	if ( cue == NULL || cue->GetState( ) == DS_DEFAULTED ) {
		gameLocal.Warning( "JKX: missing Gonk charging cue on '%s'", GetName( ) );
	} else {
		player.StartSoundShader( cue, SND_CHANNEL_ITEM, 0, false, NULL );
	}
	if ( jkx::LogEnabled( d_ai, 2 ) ) {
		gameLocal.Printf( "JKX_GONK_TRANSFER actor=%s amount=%d player=%d reserve=%d\n", GetName( ), amount,
						  charge + amount, reserve );
	}
}
