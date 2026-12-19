#pragma once

#include "../force/Powers.h"
#include "../gamesys/PlayerAnimation.h"

namespace jkx {

// Outcast SP forceSpeedValue. Durations are measured on the slowed simulation clock.
inline float ForceSpeedScale( int rank ) {
	return 1.0f - 0.25f * idMath::ClampInt( 0, 3, rank );
}

inline float PlayerForceTimeScale( const idPlayer &player ) {
	if ( player.health <= 0 ) {
		return 1.0f;
	}
	const int speed = player.spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time
						  ? player.spawnArgs.GetInt( "force_speed_level" )
						  : 0;
	return ForceSpeedScale( Max( speed, ActiveRank( player, campaignPower_t::Rage ) - 1 ) );
}

inline float ForceMovementRate( const idActor &actor ) {
	if ( actor.spawnArgs.GetInt( "force_speed_until" ) <= gameLocal.time ) {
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
		 actor.spawnArgs.GetInt( "force_speed_until" ) <= gameLocal.time ) {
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
	// Compensate only the gameplay clock. Q4's weapon wheel independently
	// slows the whole simulation, including the character.
	return CampaignAnimationRate( variant, PlayerForceTimeScale( *player ), &actor == player,
								  actor.spawnArgs.GetBool( "script_player_locked" ), boss, leap );
}

} // namespace jkx
