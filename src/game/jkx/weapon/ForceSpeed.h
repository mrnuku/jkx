// Copyright (C) 2026 JKX
#pragma once

#include "../force/Powers.h"
#include "../force/Speed.h"
#include "../gamesys/PlayerAnimation.h"

namespace jkx {

inline void PresentSpeedLoop( idPlayer &player, bool active ) {
	if ( !gameLocal.isNewFrame || !gameLocal.GetLocalPlayer( ) ) {
		return;
	}
	// The separate loop must not replace the start cue. Derive playback
	// from current state so snapshot correction and save restore can stop it.
	const int			  channel = SND_CHANNEL_CUSTOM + 2;
	const int			  index	  = player.GetSoundEmitter( );
	const idSoundEmitter *emitter = index > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) : NULL;
	const bool			  playing = emitter && emitter->CurrentlyPlaying( channel );
	if ( active == playing ) {
		return;
	}
	if ( !active ) {
		player.StopSound( channel, false );
		return;
	}
	const idDict *args =
		gameLocal.isMultiplayer ? &player.spawnArgs : gameLocal.FindEntityDefDict( "force_assets", false );
	const char *cue = args ? args->GetString( "snd_speed_loop" ) : "";
	if ( *cue ) {
		const idSoundShader *sound = declManager->FindSound( cue, false );
		if ( sound ) {
			player.StartSoundShader( sound, channel, 0, false, NULL );
		}
	}
}

inline float PlayerForceTimeScale( const idPlayer &player ) {
	if ( player.health <= 0 ) {
		return 1.0f;
	}
	const int speed = SpeedActive( gameLocal.time, player.spawnArgs.GetInt( "force_speed_until" ) )
						  ? player.spawnArgs.GetInt( "force_speed_level" )
						  : 0;
	return CampaignSpeedScale( speed, ActiveRank( player, campaignPower_t::Rage ) );
}

// Both NPC_UpdateAngles paths compensate Speed alone. Academy PmoveSingle
// also compensates Rage, using the same single simulation clock.
inline float ForceMovementRate( const idActor &actor, bool translation = false ) {
	if ( !SpeedActive( gameLocal.time, actor.spawnArgs.GetInt( "force_speed_until" ) ) &&
		 !( translation && ActiveRank( actor, campaignPower_t::Rage ) ) ) {
		return 1.0f;
	}
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	return player != NULL ? 1.0f / PlayerForceTimeScale( *player ) : 1.0f;
}

inline bool LongLeapAnimation( const char *clip ) {
	return !idStr::Cmp( clip, "BOTH_FORCELONGLEAP_START" ) || !idStr::Cmp( clip, "BOTH_FORCELONGLEAP_ATTACK" ) ||
		   !idStr::Cmp( clip, "BOTH_FORCELONGLEAP_LAND" );
}

inline void SetBodyPlaybackRate( idAnimator &animator, int channel, int animation, float timeScaleMod ) {
	idAnimBlend *pose = animator.CurrentAnim( channel );
	if ( pose->AnimNum( ) == animation && pose->Anim( ) ) {
		// Compose from the source, not last frame's rate. SetPlaybackRate
		// retains the current stride when Speed starts or wears off.
		const float baseRate = animator.PlaybackRateScale( ) * pose->Anim( )->GetPlaybackRate( );
		pose->SetPlaybackRate( gameLocal.time, baseRate * timeScaleMod );
	}
}

// PM_SetAnimFinal samples Speed before changing the current legs pose.
// A torso command must not retime an unrelated gait or lower-body hold.
inline void SetScriptedPlaybackRate( idAnimator &animator, float timeScaleMod, bool fullBody ) {
	if ( timeScaleMod == 1.0f ) {
		return;
	}
	const int animation = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimNum( );
	SetBodyPlaybackRate( animator, ANIMCHANNEL_TORSO, animation, timeScaleMod );
	if ( fullBody ) {
		SetBodyPlaybackRate( animator, ANIMCHANNEL_LEGS, animation, timeScaleMod );
	}
}

inline float GetTimeScaleMod( idActor &actor ) {
	if ( gameLocal.isMultiplayer || gameLocal.inCinematic ||
		 !SpeedActive( gameLocal.time, actor.spawnArgs.GetInt( "force_speed_until" ) ) ) {
		return 1.0f;
	}
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player ) {
		return 1.0f;
	}
	const gameVariant_t variant = GameVariant( actor.GetGameTitle( ), false );
	const bool			boss =
		variant == gameVariant_t::JK2SP && ( ForceClass( actor, "tavion" ) || ForceClass( actor, "desann" ) );
	const bool leap = variant == gameVariant_t::JK3SP &&
					  LongLeapAnimation( actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( ) );
	// MatrixTimeSP owns the camera lifetime, even on a prolonged fall.
	// PM_GetTimeScaleMod leaves everyone in slow motion during this shot.
	// Compensate only the gameplay clock. Q4's weapon wheel independently
	// slows the whole simulation, including the character.
	return CampaignAnimationRate( variant, PlayerForceTimeScale( *player ), &actor == player,
								  actor.spawnArgs.GetBool( "script_player_locked" ), boss, leap,
								  player->spawnArgs.FindKey( "matrixStart" ) != NULL );
}

} // namespace jkx
