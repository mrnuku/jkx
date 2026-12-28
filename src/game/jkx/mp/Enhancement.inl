// Copyright (C) 2026 JKX
// The four timed powers share forceAllowDeactivateTime with Speed and
// Mind Trick. Seeing has its own independent loop and may coexist with
// any of the other three powers.
static const char *EnhancementRankKeyMP( int power ) {
	switch ( power ) {
		case jkx::forceLoadout_t::Protect:
			return "force_protect_level";
		case jkx::forceLoadout_t::Absorb:
			return "force_absorb_level";
		case jkx::forceLoadout_t::Rage:
			return "force_rage_level";
		case jkx::forceLoadout_t::See:
			return "force_sight_level";
		default:
			return NULL;
	}
}

bool jkxMultiplayerPlayer::ToggleEnhancementMP( int power ) {
	const char *key = EnhancementRankKeyMP( power );
	if ( !key || health <= 0 || spectating ) {
		return false;
	}
	const int  now	   = gameLocal.time;
	const int  rank	   = ForceRank( key );
	const bool allowed = CanStartForcePower( power );
	bool	   started;
	if ( power == jkx::forceLoadout_t::See ) {
		if ( ( !allowed && !predicted.seeingUntil ) ||
			 !jkx::ForceSeeingMP( rank, now, predicted.forcePower, predicted.seeingUntil,
								  predicted.speedCancelTime ) ) {
			return false;
		}
		started = predicted.seeingUntil != 0;
		if ( d_predictionLog.GetBool( ) && gameLocal.isNewFrame ) {
			gameLocal.Printf( "JKX_SEE slot=%d time=%d until=%d energy=%d\n", entityNumber, now, predicted.seeingUntil,
							  predicted.forcePower );
		}
	} else {
		if ( !predicted.enhancement.Toggle( power, rank, now, health, predicted.forcePower, predicted.speedCancelTime,
											allowed ) ) {
			return false;
		}
		started = predicted.enhancement.Active( ) != 0;
	}
	if ( started ) {
		jkx::BotForceSoundMP( entityNumber );
		predicted.speedCancelTime = jkx::ForceCancelTimeMP( now, predicted.speedCancelTime, false );
		predicted.trickCancelTime = predicted.speedCancelTime;
		if ( gameLocal.isServer ) {
			const char *cue = power == jkx::forceLoadout_t::Protect	 ? "snd_protect"
							  : power == jkx::forceLoadout_t::Absorb ? "snd_absorb"
							  : power == jkx::forceLoadout_t::Rage	 ? "snd_rage"
																	 : "snd_see";
			const int	channel =
				power == jkx::forceLoadout_t::Rage ? SND_CHANNEL_CUSTOM + jkx::rageTrackerMP : SND_CHANNEL_ANY;
			StartSound( cue, channel, 0, true, NULL );
		}
	}
	return true;
}

void jkxMultiplayerPlayer::ClearEnhancementMP( ) {
	predicted.enhancement.Stop( gameLocal.time );
	predicted.enhancement.dodgeAnim	 = 0;
	predicted.enhancement.dodgeUntil = 0;
	predicted.seeingUntil			 = 0;
}

void jkxMultiplayerPlayer::UpdateEnhancementMP( ) {
	if ( gameLocal.isClient && !IsLocalClient( ) ) {
		return;
	}
	const int				now = gameLocal.time;
	const jkx::forceUseMP_t use = ForceUse( );
	if ( predicted.enhancement.dodgeUntil < now || predicted.handUntil > now || jkx::KnockedDown( predicted.hand ) ) {
		predicted.enhancement.dodgeAnim	 = 0;
		predicted.enhancement.dodgeUntil = 0;
	}
	if ( predicted.seeingUntil && ( predicted.seeingUntil < now || !use.CanUseFPNow( jkx::forceLoadout_t::See ) ||
									!ForceRank( "force_sight_level" ) ) ) {
		predicted.seeingUntil = 0;
	}
	const int power = predicted.enhancement.Active( );
	if ( !power ) {
		return;
	}
	// The owner can replay energy and the Rage stop decision. Hit points
	// themselves are authoritative, just as they are for instant healing.
	int remaining = health;
	predicted.enhancement.Update( GetGameTitle( ) == jkx::GAME_JK3, ForceRank( EnhancementRankKeyMP( power ) ), now,
								  use.CanUseFPNow( power ), predicted.forcePower, remaining );
	if ( gameLocal.isServer ) {
		health = remaining;
	}
}

void jkxMultiplayerPlayer::PresentEnhancementMP( ) {
	if ( !gameLocal.isNewFrame || !gameLocal.GetLocalPlayer( ) ) {
		return;
	}
	const bool					visible = health > 0 && !spectating && !IsHidden( );
	const int					now		= GestureTime( );
	const jkx::enhancementMP_t &state	= predicted.enhancement;
	const int  active = visible && ( state.rageUntil >= now || state.protectUntil >= now || state.absorbUntil >= now )
							? state.Active( )
							: 0;
	const bool seeing = visible && predicted.seeingUntil && predicted.seeingUntil >= now;
	const int  index  = GetSoundEmitter( );
	const idSoundEmitter *emitter	   = index > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) : NULL;
	const int			  bodyChannel  = SND_CHANNEL_CUSTOM + 3;
	const int			  sightChannel = SND_CHANNEL_CUSTOM + 5;
	if ( active != enhancementLoop || ( active && ( !emitter || !emitter->CurrentlyPlaying( bodyChannel ) ) ) ) {
		if ( enhancementLoop ) {
			StopSound( bodyChannel, false );
		}
		enhancementLoop = active;
		if ( active ) {
			const char *cue = active == jkx::forceLoadout_t::Protect  ? "snd_protectloop"
							  : active == jkx::forceLoadout_t::Absorb ? "snd_absorbloop"
																	  : "snd_rageloop";
			StartSound( cue, bodyChannel, SSF_LOOPING, false, NULL );
		}
	}
	if ( seeing != seeingLoop || ( seeing && ( !emitter || !emitter->CurrentlyPlaying( sightChannel ) ) ) ) {
		seeingLoop = seeing;
		if ( seeing ) {
			StartSound( "snd_seeloop", sightChannel, SSF_LOOPING, false, NULL );
		} else {
			StopSound( sightChannel, false );
		}
	}
}
