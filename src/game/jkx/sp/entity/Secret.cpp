// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "Secret.h"
#include "SecretPolicy.h"

CLASS_DECLARATION( idTarget, jkxSecret )
EVENT( EV_Activate, jkxSecret::Event_Activate )
END_CLASS

void jkxSecret::Spawn( ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET || !gameLocal.world ) {
		return;
	}
	// SP_target_secret hands the authored total to ClientBegin. Native
	// world state gives new maps a fresh count and survives save/restore.
	idDict	 &world	   = gameLocal.world->spawnArgs;
	const int previous = world.GetInt( "newTotalSecrets" );
	const int total	   = jkx::SecretTotal( previous, spawnArgs.GetInt( "total_secrets" ) );
	if ( total != previous ) {
		world.SetInt( "newTotalSecrets", total );
	}
}

void jkxSecret::Event_Activate( idEntity *activator ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::TITLE_UNSET || IsUseInactive( ) ) {
		return;
	}
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player ) {
		return;
	}
	// Raven always credits the player, even if a script or NPC triggered
	// the sound. One-shot ownership stays with the referring trigger.
	player->DiscoverSecretArea( spawnArgs.GetString( "description" ) );
	const idSoundShader *sound = declManager->FindSound( spawnArgs.GetString( "snd_secret" ), false );
	if ( sound ) {
		idEntity *emitter = activator ? activator : this;
		emitter->StartSoundShader( sound, SND_CHANNEL_ANY, 0, false, NULL );
	}
	player->playerView.ShowSecretNotice( );
}
