// Copyright (C) 2026 JKX
#pragma once

#include "../../Projectile.h"
#include "NPC.h"
#include "MarkState.h"
#include "MarkPolicy.h"
#include "DroidDeath.h"
#include "../OutcastRandom.h"
#include "../gamesys/Timer.h"
#include "../weapon/SaberBlade.h"

namespace jkx {
inline bool IsMarkJK3MP( const jkxNPC &actor ) {
	if ( !gameLocal.isMultiplayer || actor.GetGameTitle( ) != GAME_JK3 ) {
		return false;
	}
	const char *kind = actor.spawnArgs.GetString( "npc_class" );
	return !idStr::Icmp( kind, "mark1" ) || !idStr::Icmp( kind, "mark2" );
}

// Both the projectile hull and hitscan can stop at the native clip box.
// Resolve the direct hit on the posed GLM surface, not the nearest joint.
inline const char *MarkHitSurface( idActor &actor, const idVec3 &point, const idVec3 &dir ) {
	const int handle = actor.GetModelDefHandle( );
	if ( handle < 0 || dir.LengthSqr( ) <= 0 ) {
		return NULL;
	}
	const idVec3 ray = dir.ToNormal( ) * actor.GetPhysics( )->GetBounds( ).Size( ).Length( );
	modelTrace_t hit;
	return gameRenderWorld->ModelTrace( hit, handle, point - ray, point + ray, 0 ) ? hit.surfaceName : NULL;
}

inline void MarkDeathFX( idActor &actor, const idVec3 &left, bool second ) {
	const bool	 arena	= gameLocal.isMultiplayer;
	const idVec3 center = OutcastActorOrigin( actor ) + idVec3( 0, 0, HeavyDroidDeathOffset( ) );
	for ( int i = 0; i < ( second ? 1 : 3 ); ++i ) {
		const idVec3 point = second ? center : center - left * MarkDeathRight( i );
		gameLocal.PlayEffect( actor.spawnArgs, arena ? "fx_droid_death" : "fx_death", point,
							  idVec3( 0, 0, 1 ).ToMat3( ), false, vec3_origin, arena );
	}
	actor.StartSound( arena ? "snd_droid_death" : "snd_explode", SND_CHANNEL_ANY, 0, arena, NULL );
}

inline bool MarkSocket( idActor &actor, const char *name, idVec3 &origin, idMat3 &axis ) {
	const jointHandle_t joint =
		actor.GetAnimator( )->GetJointHandle( actor.spawnArgs.GetString( va( "%s_joint", name ) ) );
	if ( joint == INVALID_JOINT || !actor.GetJointWorldTransform( joint, gameLocal.time, origin, axis ) ) {
		return false;
	}
	origin += actor.spawnArgs.GetVector( va( "%s_offset", name ) ) * axis;
	axis = actor.spawnArgs.GetAngles( va( "%s_angles", name ) ).ToMat3( ) * axis;
	return true;
}

inline void MarkAttackNoise( idActor &actor ) {
	// Mark1_AttackDecision leaves the chatter silent but still rolls its
	// deadline before checking whether the enemy has died.
	const int now = gameLocal.time;
	if ( TimerDone( actor.spawnArgs, "patrolNoise", now ) && TimerDone( actor.spawnArgs, "angerNoise", now ) ) {
		actor.spawnArgs.SetInt( "patrolNoise", now + 4000 + jk2::RandomInteger( gameLocal.random, 6001 ) );
	}
}

inline void MarkEndBurst( idActor &actor ) {
	idAnimator *rig	 = actor.GetAnimator( );
	const int	clip = rig->GetAnim( "BOTH_ATTACK1" );
	if ( clip && rig->CurrentAnim( ANIMCHANNEL_ALL )->AnimNum( ) == clip ) {
		rig->Clear( ANIMCHANNEL_ALL, gameLocal.time, 0 );
	}
}

inline bool MarkPose( idActor &actor, const char *name, int channel ) {
	idAnimator *rig	 = actor.GetAnimator( );
	const int	clip = rig->GetAnim( name );
	if ( !clip ) {
		return false;
	}
	if ( rig->CurrentAnim( channel )->AnimNum( ) != clip ) {
		rig->PlayAnim( channel, clip, gameLocal.time, 0 );
	}
	return MarkTransitionComplete( clip, rig->CurrentAnim( channel )->AnimNum( ),
								   rig->CurrentAnim( channel )->GetEndTime( ), gameLocal.time );
}

inline void MarkSecondTransition( idActor &actor, markAction_t action, int now ) {
	switch ( action ) {
		case markAction_t::GET_UP:
			actor.spawnArgs.SetInt( "markStance", static_cast<int>( markStance_t::RISING ) );
			MarkPose( actor, "BOTH_RUN1STOP", ANIMCHANNEL_ALL );
			// Give the droid time to run before it tries to drop again.
			actor.spawnArgs.SetInt( "runTime", now + 3000 + jk2::RandomInteger( gameLocal.random, 5001 ) );
			break;
		case markAction_t::RISE:
			actor.spawnArgs.SetBool( "sentry_shielded", false );
			if ( MarkPose( actor, "BOTH_RUN1START", ANIMCHANNEL_ALL ) ) {
				actor.spawnArgs.SetInt( "markStance", static_cast<int>( markStance_t::UP ) );
			}
			break;
		case markAction_t::LOWER:
			actor.spawnArgs.SetInt( "markStance", static_cast<int>( markStance_t::DROPPING ) );
			break;
		case markAction_t::DROP:
			// Refresh on each dropping tick. The last roll delays standing
			// when the enemy keeps moving in and out of sight.
			actor.spawnArgs.SetInt( "downTime", now + 3000 + jk2::RandomInteger( gameLocal.random, 6001 ) );
			if ( MarkPose( actor, "BOTH_RUN1STOP", ANIMCHANNEL_ALL ) ) {
				actor.spawnArgs.SetBool( "sentry_shielded", true );
				actor.spawnArgs.SetInt( "markStance", static_cast<int>( markStance_t::DOWN ) );
			}
			break;
		default:
			break;
	}
}

inline void MarkFire( idActor &actor, idEntity *target, bool second, bool rocket, bool dying ) {
	const int bolt = MarkBarrel( second, rocket, dying, actor.spawnArgs.GetInt( "markBarrel" ) );
	if ( !rocket && !second && !dying ) {
		actor.spawnArgs.SetInt( "markBarrel", bolt );
	}
	idVec3 muzzle;
	idMat3 axis;
	if ( !MarkSocket( actor, va( "flash%d", bolt ), muzzle, axis ) ) {
		return;
	}
	idVec3 forward = axis[ 0 ];
	if ( !dying && target ) {
		const idVec3 head = target->IsType( idActor::Type ) ? jk2::ActorHeadSpot( *static_cast<idActor *>( target ) )
															: target->GetPhysics( )->GetAbsBounds( ).GetCenter( );
		forward			  = head - muzzle;
		if ( forward.Normalize( ) == 0 ) {
			return;
		}
	}
	if ( !rocket || dying ) {
		gameLocal.PlayEffect( actor.spawnArgs, "fx_muzzle", muzzle, forward.ToMat3( ), false, vec3_origin,
							  gameLocal.isServer );
	}
	actor.StartSound( "snd_fire", SND_CHANNEL_WEAPON, 0, gameLocal.isServer, NULL );
	idEntity *ent = gameLocal.SpawnEntityDef( rocket ? "mark_rocket_projectile" : "mark_blaster_projectile", NULL );
	if ( ent && ent->IsType( idProjectile::Type ) ) {
		idProjectile *shot = static_cast<idProjectile *>( ent );
		shot->SetInstance( actor.GetInstance( ) );
		shot->Create( &actor, muzzle, forward );
		shot->Launch( muzzle, forward, vec3_origin );
	}
}

// Mark1_RocketAttack and Mark1_BlasterAttack reach this point after
// the movement decision, once the shared attackDelay has elapsed.
inline void MarkFirstWeapon( idActor &actor, idEntity *target, bool rocket ) {
	idDict	 &args = actor.spawnArgs;
	const int now  = gameLocal.time;
	if ( rocket ) {
		args.SetInt( "attackDelay", now + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		MarkPose( actor, "BOTH_ATTACK2", ANIMCHANNEL_TORSO );
		MarkFire( actor, target, false, true, false );
		return;
	}
	const int burst = args.GetInt( "markBurst" ) + 1;
	if ( MarkBurstPause( burst, 1 + jk2::RandomInteger( gameLocal.random, 5 ) ) ) {
		MarkEndBurst( actor );
		args.SetInt( "markBurst", 0 );
		args.SetInt( "attackDelay", now + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
		return;
	}
	args.SetInt( "markBurst", burst );
	if ( TimerDone( args, "attackDelay2", now ) ) {
		// Raven's Q_irand(50, 50) still advances the random stream.
		args.SetInt( "attackDelay2", now + 50 + jk2::RandomInteger( gameLocal.random, 1 ) );
		MarkFire( actor, target, false, false, false );
		MarkPose( actor, "BOTH_ATTACK1", ANIMCHANNEL_ALL );
	}
}

inline void MarkSecondBlaster( idActor &actor, idEntity *target, bool up ) {
	actor.spawnArgs.SetInt( "attackDelay", gameLocal.time + ( up ? 500 : 100 ) +
											   jk2::RandomInteger( gameLocal.random, up ? 1501 : 401 ) );
	MarkFire( actor, target, true, false, false );
}
}
