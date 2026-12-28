// Copyright (C) 2026 JKX
#include "ForceDodge.h"
#include "../combat/HitLocation.h"

static idCVar g_forceDodge( "g_forceDodge", "1", CVAR_GAME | CVAR_INTEGER | CVAR_NOCHEAT,
							"Disruptor evasion: 0 off, 1 Seeing, 2 Speed" );

bool jkxMultiplayerPlayer::DodgingMP( ) const {
	return predicted.enhancement.dodgeAnim && predicted.enhancement.dodgeUntil >= gameLocal.time;
}

const char *jkxMultiplayerPlayer::DodgePoseMP( ) const {
	const int anim = predicted.enhancement.dodgeAnim;
	if ( !anim || anim > 4 || predicted.enhancement.dodgeUntil < GestureTime( ) ) {
		return NULL;
	}
	static const char *const clips[] = { NULL, "BOTH_DODGE_FL", "BOTH_DODGE_FR", "BOTH_DODGE_L", "BOTH_DODGE_R" };
	return clips[ anim ];
}

bool jkxMultiplayerPlayer::JediDodgeEvasionMP( const idVec3 &point ) {
	if ( !gameLocal.isServer || health <= 0 || spectating ) {
		return false;
	}
	const int  now		= gameLocal.time;
	const int  mode		= g_forceDodge.GetInteger( );
	const int  speed	= ForceRank( "force_speed_level" );
	const int  sight	= predicted.seeingUntil && predicted.seeingUntil >= now ? ForceRank( "force_sight_level" ) : 0;
	const jkxSaberMoveController *moves = weapon && weapon->IsType( jkxWeaponSaber::Type )
											  ? &static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( )
											  : NULL;
	const bool busy		= WeaponDropping( ) || WeaponRaising( ) || WeaponHandActive( ) || predicted.handUntil > now ||
						  jkx::DodgeWeaponBusyMP( now, weapon ? weapon->GetNextAttackTime( ) : 0,
												  moves && moves->Current( ) != jkx::LS_READY ? moves->EndTime( ) : 0,
												  moves ? moves->LockWeaponUntil( ) : 0 );
	const bool active	= predicted.levitating || jkx::TrickActiveMP( predicted.trickUntil, now ) ||
						  predicted.seeingUntil || ForceSpeedActive( now ) || predicted.enhancement.Active( ) ||
						  predicted.gripUntil || predicted.lightningUntil || predicted.drainUntil;
	const bool grounded = static_cast<idPhysics_Player *>( GetPlayerPhysics( ) )->HasWalkableSupport( );
	if ( !jkx::CanDodgeMP( mode, grounded, busy, sight, active, speed, predicted.forcePower ) ||
		 ( mode == 2 &&
		   ( !CanStartForcePower( jkx::forceLoadout_t::Speed ) || 1 + gameLocal.random.RandomInt( 7 ) > speed ) ) ) {
		return false;
	}
	const int anim = jkx::DodgeAnimMP( jkx::GetHitLocation( *this, INVALID_JOINT, &point ) );
	if ( !anim ) {
		return false;
	}
	predicted.enhancement.dodgeAnim	 = anim;
	predicted.enhancement.dodgeUntil = now + 300;
	if ( mode == 2 ) {
		predicted.speedCancelTime = now + 1500;
		predicted.trickCancelTime = predicted.speedCancelTime;
		const bool academy		  = GetGameTitle( ) == jkx::GAME_JK3;
		if ( jkx::DodgeSpeedMP( academy, now, predicted.forcePower, predicted.speedUntil ) && !academy ) {
			predicted.speedScale = 2.0f;
		}
	}
	StartSound( "snd_speed", SND_CHANNEL_BODY, 0, true, NULL );
	return true;
}
