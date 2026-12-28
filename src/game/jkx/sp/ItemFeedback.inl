// Copyright (C) 2026 JKX
#include "ItemFeedback.h"

void jkx::PlayOpticsCueSP( idPlayer &player, bool enable ) {
	if ( gameLocal.isMultiplayer || gameLocal.CampaignTitle( ) == TITLE_UNSET ) {
		return;
	}
	const char			*title = player.GetGameTitle( ) == GAME_JK3 ? "jk3" : "jk2";
	const idSoundShader *sound = declManager->FindSound( va( "%s/zoom%s", title, enable ? "start" : "end" ), false );
	if ( sound ) {
		player.StartSoundShader( sound, SND_CHANNEL_ANY, 0, false, NULL );
	}
}

void jkx::LockedWeaponSpeechSP( idPlayer &player, bool jumping ) {
	if ( gameLocal.isMultiplayer || &player != gameLocal.GetLocalPlayer( ) ||
		 gameLocal.CampaignTitle( ) == TITLE_UNSET ) {
		return;
	}
	idDict &args = player.spawnArgs;
	if ( !args.GetBool( "lock_player_weapons" ) ||
		 !LockedSpeechReadySP( gameLocal.time, args.GetInt( "speechDebounceTime" ), args.GetInt( "voiceTaskUntil" ),
							   gameLocal.inCinematic || gameLocal.GetCamera( ) != NULL ) ) {
		return;
	}
	// CG_PlayerLockedWeaponSpeech shares one debounce between movement and
	// weapons. Never interrupt a scripted CHAN_VOICE task for a refusal.
	const char *line = jumping ? "16kyk007" : gameLocal.random.RandomFloat( ) > .5f ? "09kyk015" : "09kyk016";
	args.SetInt( "speechDebounceTime", gameLocal.time + 3000 );
	// Like CG_TryPlayCustomSound, a missing cue still spends the cooldown.
	// Academy names Kyle's lines but ships none of the three recordings.
	const char			*title = player.GetGameTitle( ) == GAME_JK3 ? "jk3" : "jk2";
	const idSoundShader *sound = declManager->FindSound( va( "%s/%s", title, line ), false );
	if ( sound ) {
		player.StartSoundShader( sound, SND_CHANNEL_VOICE, 0, false, NULL );
	}
}

void jkx::ItemFeedbackSP( idPlayer &player, const idDict &data ) {
	if ( gameLocal.isMultiplayer || &player != gameLocal.GetLocalPlayer( ) ||
		 gameLocal.CampaignTitle( ) == TITLE_UNSET ) {
		return;
	}
	const bool	  academy = player.GetGameTitle( ) == GAME_JK3;
	const idDict *strings = gameLocal.FindEntityDefDict( academy ? "jk3_presentation" : "jk2_presentation", false );
	if ( !strings ) {
		return;
	}
	const char *source = data.GetString( "source_classname", data.GetString( "source_class" ) );
	const char *prefix = strings->GetString( "pickup_PICKUPLINE" );
	const char *name   = strings->GetString( va( "pickup_%s", source ) );
	if ( !*prefix || !*name ) {
		return;
	}
	idStr text = common->GetLocalizedString( prefix );
	text += " ";
	text += common->GetLocalizedString( name );
	// Outcast prints this line only to the console. Academy replaces the
	// prior HUD line for five seconds, independently of the shorter icon.
	if ( academy ) {
		player.spawnArgs.Set( "cg_WeaponPickupText", text );
		player.spawnArgs.SetInt( "weaponPickupTextTime", PickupTextUntilSP( academy, gameLocal.time ) );
	} else {
		gameLocal.Printf( "%s\n", text.c_str( ) );
	}
}
