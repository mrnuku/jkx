#include "../entity/Hazard.h"
#include "HazardVoice.h"
#include "../../mp/match/MatchDeadline.h"

enum {
	HAZARD_FALL,
	HAZARD_SPACE
};

void jkxMultiplayerPlayer::ThinkMatchPaused( int deltaMsec ) {
	idPlayer::ThinkMatchPaused( deltaMsec );
	if ( fallLife ) {
		mpMatchShiftTimeOrigin( fallTime, deltaMsec );
	}
	mpMatchShiftOptionalDeadline( otherKillerTime, deltaMsec );
	mpMatchShiftOptionalDeadline( otherKillerDebounceTime, deltaMsec );
	mpMatchShiftOptionalDeadline( spaceSuffocation, deltaMsec );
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
	if ( gameLocal.isServer && attacker && attacker != this && attacker->IsType( idPlayer::Type ) ) {
		otherKiller				= static_cast<idPlayer *>( attacker );
		otherKillerTime			= gameLocal.time + 5000;
		otherKillerDebounceTime = gameLocal.time + 100;
	}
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
		idPlayer *killer = otherKiller.GetEntity( );
		if ( !killer || otherKillerTime <= gameLocal.time || killer->GetInstance( ) != GetInstance( ) ) {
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

void jkxMultiplayerPlayer::SpaceTouch( idEntity &volume ) {
	if ( !gameLocal.isServer || spectating || GetGameTitle( ) != jkx::GAME_JK3 || !InSpaceJK3MP( *this, volume ) ) {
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
	if ( !volume || !InSpaceJK3MP( *this, *volume ) ) {
		if ( gameLocal.isServer ) {
			spaceVolume = NULL;
			spaceLife	= 0;
			SendHazard( HAZARD_SPACE );
		}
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
