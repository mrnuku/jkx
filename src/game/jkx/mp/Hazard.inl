// Copyright (C) 2026 JKX
#include "../entity/Hazard.h"
#include "HazardVoice.h"
#include "../../mp/match/MatchDeadline.h"

enum {
	HAZARD_FALL,
	HAZARD_SPACE
};

static void ShiftEnhancementMP( jkx::enhancementMP_t &state, int deltaMsec ) {
	mpMatchShiftOptionalDeadline( state.rageUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( state.protectUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( state.absorbUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( state.rageRecovery, deltaMsec );
	mpMatchShiftOptionalDeadline( state.noLightningTime, deltaMsec );
	mpMatchShiftOptionalDeadline( state.rageDrainTime, deltaMsec );
	mpMatchShiftOptionalDeadline( state.protectDrainTime, deltaMsec );
	mpMatchShiftOptionalDeadline( state.absorbDrainTime, deltaMsec );
	mpMatchShiftOptionalDeadline( state.dodgeUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( state.pushEffectTime, deltaMsec );
}

void jkxMultiplayerPlayer::ThinkMatchPaused( int deltaMsec ) {
	idPlayer::ThinkMatchPaused( deltaMsec );
	if ( shieldLines ) {
		shieldLines->Shift( deltaMsec );
	}
	mpMatchShiftOptionalDeadline( holocronTouch.until, deltaMsec );
	if ( scriptPose.life ) {
		for ( jkx::scriptChannelJK3MP_t &channel : scriptPose.channels ) {
			if ( channel.animation ) {
				mpMatchShiftTimeOrigin( channel.start, deltaMsec );
				mpMatchShiftOptionalDeadline( channel.end, deltaMsec );
			}
		}
	}
	jkx::ShiftPainMP( damageFeedback, painEvent, deltaMsec );
	mpMatchShiftOptionalDeadline( lookTime, deltaMsec );
	if ( BrokenLimbsJK3( ) ) {
		mpMatchShiftTimeOrigin( armInjury.start, deltaMsec );
	}
	if ( deathPose.life == predicted.life && deathPose.number ) {
		mpMatchShiftTimeOrigin( deathPose.time, deltaMsec );
	}
	mpMatchShiftOptionalDeadline( useDelay, deltaMsec );
	mpMatchShiftOptionalDeadline( hacking.until, deltaMsec );
	mpMatchShiftOptionalDeadline( buttonHold.until, deltaMsec );
	mpMatchShiftOptionalDeadline( repairHold.until, deltaMsec );
	if ( medLoop ) {
		mpMatchShiftOptionalDeadline( isMedHealed, deltaMsec );
		mpMatchShiftOptionalDeadline( isMedSupplied, deltaMsec );
		UpdateDispenserSoundJK3MP( );
	}
	mpMatchShiftOptionalDeadline( retrieveAfter, deltaMsec );
	predicted.flight.ShiftFlightTime( deltaMsec );
	mpMatchShiftOptionalDeadline( predictedTurnTime, deltaMsec );
	mpMatchShiftOptionalDeadline( saberAttackWound, deltaMsec );
	mpMatchShiftOptionalDeadline( saberIdleWound, deltaMsec );
	if ( grappleUntil ) {
		mpMatchShiftTimeOrigin( grappleStart, deltaMsec );
		mpMatchShiftOptionalDeadline( grappleUntil, deltaMsec );
	}
	mpMatchShiftOptionalDeadline( riderSolidUntil, deltaMsec );
	const char *deadlines[] = { "privateDuelUntil", "privateDuelGestureUntil", "privateDuelCooldown",
								"jkKickUntil",		"voiceRewardUntil",		   "voiceCarnageUntil" };
	for ( const char *key : deadlines ) {
		int deadline = spawnArgs.GetInt( key );
		if ( deadline ) {
			mpMatchShiftOptionalDeadline( deadline, deltaMsec );
			spawnArgs.SetInt( key, deadline );
		}
	}
	if ( fallLife ) {
		mpMatchShiftTimeOrigin( fallTime, deltaMsec );
	}
	mpMatchShiftOptionalDeadline( otherKillerTime, deltaMsec );
	mpMatchShiftOptionalDeadline( otherKillerDebounceTime, deltaMsec );
	mpMatchShiftOptionalDeadline( spaceSuffocation, deltaMsec );
	ShiftEnhancementMP( predicted.enhancement, deltaMsec );
	mpMatchShiftOptionalDeadline( teamPowerReady[ 0 ], deltaMsec );
	mpMatchShiftOptionalDeadline( teamPowerReady[ 1 ], deltaMsec );
	mpMatchShiftOptionalDeadline( teamPowerUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.seeingUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.speedUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.speedCancelTime, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.trickUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.trickCancelTime, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.forceRegenTime, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.throwReady, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.handUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.lightningUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.lightningReady, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.gripUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.gripReady, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.gripDamageTime, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.grippedUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.jumpAddTime, deltaMsec );
	mpMatchShiftOptionalDeadline( gripMoveTime, deltaMsec );
	mpMatchShiftOptionalDeadline( gripSoundTime, deltaMsec );
	if ( predicted.gripUntil ) {
		mpMatchShiftTimeOrigin( gripStarted, deltaMsec );
	}
	mpMatchShiftOptionalDeadline( predicted.drainUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.drainHandUntil, deltaMsec );
	mpMatchShiftOptionalDeadline( predicted.drainReady, deltaMsec );
	mpMatchShiftOptionalDeadline( forcePowerSoundDebounce, deltaMsec );

	// Snapshot correction during a pause must not reintroduce the old
	// deadlines. Leave the server's last sent sample untouched so the
	// first unpaused EndMove publishes the new authoritative deadlines.
	if ( gameLocal.isClient && deltaMsec > 0 ) {
		for ( int i = -1; i < enhancementNetwork.count; ++i ) {
			jkx::enhancementSampleMP_t &sample = i < 0 ? enhancementNetwork.current : enhancementNetwork.pending[ i ];
			ShiftEnhancementMP( sample.state, deltaMsec );
			mpMatchShiftOptionalDeadline( sample.seeingUntil, deltaMsec );
		}
		for ( int i = -1; i < drainNetwork.count; ++i ) {
			jkx::drainSampleMP_t &sample = i < 0 ? drainNetwork.current : drainNetwork.pending[ i ];
			mpMatchShiftOptionalDeadline( sample.until, deltaMsec );
			mpMatchShiftOptionalDeadline( sample.hand, deltaMsec );
			mpMatchShiftOptionalDeadline( sample.ready, deltaMsec );
		}
	}
}

void jkxMultiplayerPlayer::SendHazard( int state ) {
	static_assert( EVENT_HAZARD < 256 && MAX_EVENT_PARAM_SIZE >= 9 );
	byte	 buffer[ 9 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteLong( predicted.life );
	msg.WriteByte( state );
	msg.WriteLong( state == HAZARD_FALL ? fallTime : spaceVolume.GetSpawnId( ) );
	ServerSendInstanceEvent( EVENT_HAZARD, &msg, false, -1 );
}

void jkxMultiplayerPlayer::RememberPusher( idEntity *attacker ) {
	if ( gameLocal.isServer && attacker && attacker != this && attacker->GetInstance( ) == GetInstance( ) &&
		 ( attacker->IsType( idPlayer::Type ) ||
		   ( GetGameTitle( ) == jkx::GAME_JK3 && attacker->IsType( jkxMount::Type ) ) ) ) {
		otherKiller				= static_cast<idActor *>( attacker );
		otherKillerTime			= gameLocal.time + 5000;
		otherKillerDebounceTime = gameLocal.time + 100;
	}
}

idActor *jkxMultiplayerPlayer::RecentPusherMP( bool crew ) const {
	// ClientThink_real and ordinary falls require time left. The special
	// zero-delay crew kill in player_die includes the last millisecond.
	if ( otherKillerTime <= 0 || otherKillerTime < gameLocal.time || ( !crew && otherKillerTime == gameLocal.time ) ) {
		return NULL;
	}
	idActor *pusher = otherKiller.GetEntity( );
	return pusher && pusher->GetInstance( ) == GetInstance( ) ? pusher : NULL;
}

idEntity *jkxMultiplayerPlayer::HazardKillerJK3MP( idEntity *attacker, const char *damageDefName ) const {
	// player_die also transfers MOD_TRIGGER_HURT and MOD_CRUSH. A live
	// actor supplied by the trigger as its activator keeps the kill.
	if ( attacker && attacker != this && attacker->IsType( idActor::Type ) ) {
		return attacker;
	}
	if ( !idStr::Icmp( damageDefName, "damage_hazard_unprotected" ) ||
		 !idStr::Icmp( damageDefName, "damage_mover_crush" ) ) {
		if ( idActor *pusher = RecentPusherMP( ) ) {
			return pusher;
		}
	}
	return attacker;
}

bool jkxMultiplayerPlayer::FallingToDeath( ) const {
	return fallLife && fallLife == predicted.life && gameLocal.time >= fallTime && !spectating;
}

float jkxMultiplayerPlayer::FallFade( ) const {
	return FallingToDeath( ) ? Min( 1.0f, float( gameLocal.time - fallTime ) / ( jkx::FALL_FADE_TIME / 2 ) ) : 0.0f;
}

void jkxMultiplayerPlayer::FallView( renderView_t &view ) const {
	if ( FallingToDeath( ) ) {
		// In both CG_CalcViewValues paths, derive look angles from the old
		// view origin before relocating the eye to the captured fall vector.
		const idVec3 focus = jkx::OutcastActorOrigin( *this );
		const idVec3 look  = focus - view.vieworg;
		view.vieworg	   = fallOrigin;
		if ( look.LengthSqr( ) > 0 ) {
			view.viewaxis = look.ToAngles( ).ToMat3( );
		}
	}
}

void jkxMultiplayerPlayer::StartFallingToDeath( ) {
	if ( !gameLocal.isServer || spectating || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	if ( health <= 0 ) {
		CancelEvents( &EV_FallingToDeath );
		StopSound( SND_CHANNEL_VOICE, true );
		noCorpse	 = true;
		forceRespawn = true;
		return;
	}
	if ( FallingToDeath( ) || EventIsPosted( &EV_FallingToDeath ) ) {
		return;
	}
	if ( otherKillerTime > gameLocal.time ) {
		// Once over the edge, remember who pushed us through the whole fade.
		otherKillerTime			= gameLocal.time + 20000;
		otherKillerDebounceTime = gameLocal.time + 10000;
	}
	fallLife   = predicted.life;
	fallTime   = gameLocal.time;
	fallOrigin = jkx::OutcastActorOrigin( *this );
	SendHazard( HAZARD_FALL );
	jkx::HazardVoiceMP( *this, SND_CHANNEL_VOICE, SSF_IS_VO, true );
	// ClientThink_real uses a strict comparison against FALL_FADE_TIME.
	PostEventMS( &EV_FallingToDeath, jkx::FALL_FADE_TIME + 1 );
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_FALL slot=%d life=%d start=%d\n", entityNumber, predicted.life, gameLocal.time );
	}
}

void jkxMultiplayerPlayer::Event_FallingToDeath( ) {
	if ( !gameLocal.isServer || !FallingToDeath( ) ) {
		return;
	}
	const bool outcast = GetGameTitle( ) == jkx::GAME_JK2;
	if ( health > 0 ) {
		if ( d_predictionLog.GetBool( ) ) {
			gameLocal.Printf( "JKX_FALL slot=%d life=%d finish=%d\n", entityNumber, predicted.life, gameLocal.time );
		}
		idActor *killer = RecentPusherMP( );
		if ( !killer ) {
			killer = this;
		}
		noCorpse = true;
		// Outcast player_die bypasses shields. Academy's G_Damage uses
		// DAMAGE_NO_PROTECTION, but still calls CheckArmor.
		Damage( killer, killer, vec3_origin, outcast ? "damage_arena_fall" : "damage_arena_fall_jk3", 1.0f,
				INVALID_JOINT );
		noCorpse = pfl.dead;
	}
	// ClientThink_real mutes the same channel when the fatal fade expires.
	StopSound( SND_CHANNEL_VOICE, true );
	// Academy retains the regular respawn delay after G_Damage. Outcast
	// calls respawn immediately after player_die.
	if ( outcast && health <= 0 ) {
		forceRespawn = true;
	}
}

static bool InSpaceJK3MP( idPlayer &actor, idEntity &volume ) {
	// The Raven actor origin is 24 units above the base of a standing hull.
	const idVec3 point = jkx::OutcastActorOrigin( actor );
	return volume.GetPhysics( )->GetAbsBounds( ).ContainsPoint( point );
}

static bool EnclosedRiderJK3MP( const jkxMultiplayerPlayer &player ) {
	const jkxMount *mount = player.CurrentMountJK3MP( );
	return mount && mount->spawnArgs.GetBool( "veh_hideRider" ) &&
		   ( mount->OwnsSeatMP( player ) || mount->ReplicaSeatMP( player ) > 0 );
}

void jkxMultiplayerPlayer::ClearSpace( ) {
	if ( gameLocal.isServer && spaceLife ) {
		spaceVolume		 = NULL;
		spaceLife		 = 0;
		spaceSuffocation = 0;
		SendHazard( HAZARD_SPACE );
	}
}

void jkxMultiplayerPlayer::SpaceTouch( idEntity &volume ) {
	if ( !gameLocal.isServer || spectating || GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	// space_touch clears the old exposure even when the cabin puts
	// the rider's origin outside the volume touching the hull.
	if ( EnclosedRiderJK3MP( *this ) ) {
		ClearSpace( );
		return;
	}
	if ( !InSpaceJK3MP( *this, volume ) ) {
		return;
	}
	if ( !spaceVolume.GetEntity( ) ) {
		spaceSuffocation = gameLocal.time + 500;
	}
	if ( spaceVolume.GetEntity( ) != &volume ) {
		spaceVolume = &volume;
		spaceLife	= predicted.life;
		SendHazard( HAZARD_SPACE );
	}
}

void jkxMultiplayerPlayer::UpdateSpace( idPhysics_Player &physics ) {
	idEntity *volume = spaceVolume.GetEntity( );
	if ( spaceLife != predicted.life || !spaceLife ) {
		return;
	}
	if ( !volume || EnclosedRiderJK3MP( *this ) || !InSpaceJK3MP( *this, *volume ) ) {
		ClearSpace( );
		return;
	}
	if ( gameLocal.isServer && jkx::SuffocateJK3MP( gameLocal.time, spaceSuffocation ) ) {
		if ( CanTakeDamage( ) ) {
			Damage( volume, volume, vec3_origin, "damage_space", 50 + gameLocal.random.RandomInt( 21 ), INVALID_JOINT );
			if ( health > 0 ) {
				jkx::HazardVoiceMP( *this, SND_CHANNEL_VOICE, SSF_IS_VO, false );
				predicted.hand		= jkx::handExtend_t::Choke;
				predicted.handUntil = gameLocal.time + 2000;
			}
		}
		spaceSuffocation = gameLocal.time + 100 + gameLocal.random.RandomInt( 101 );
	}
	previousGravity = physics.GetGravity( );
	spaceGravity	= true;
	physics.SetGravity( physics.GetGravityNormal( ) );
	physics.SetLinearVelocity( physics.GetLinearVelocity( ) * 0.8f );
}
