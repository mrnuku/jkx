// Copyright (C) 2026 JKX
#include "LookEnemy.h"
#include "../OutcastRandom.h"
#include "../gamesys/Idle.h"

// Both SP titles check the player after movement. Use the actual Q4 pose
// as the hold, so an idle never owns a script wait or blocks a new attack.
const char *idPlayer::CheckClientIdle( const char *stance, bool busy ) {
	const int  now	   = gameLocal.time;
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	const bool hidden  = !pm_thirdPerson.GetBool( ) || zoomed || spawnArgs.GetBool( "binoculars_active" ) ||
						 spawnArgs.GetBool( "goggles_active" );
	// Q4 carries RUN and MLOOK at rest. Raven's SP idle check deliberately
	// ignores changes of view angle. Only actual action input breaks the pose.
	const bool action = ( usercmd.buttons & ~( BUTTON_RUN | BUTTON_MLOOK ) ) || ( usercmd.flags & UCF_SABER_BLOCK ) ||
						usercmd.forwardmove || usercmd.rightmove || usercmd.upmove ||
						physicsObj.GetLinearVelocity( ) != vec3_origin || jkx::PlayerLookEnemy( *this );
	const int  saved  = spawnArgs.GetInt( "idleTime" );
	const idAnimBlend *legs	   = animator.CurrentAnim( ANIMCHANNEL_LEGS );
	const char		  *current = legs->AnimFullName( );
	if ( hidden || action || busy || !jkx::StandingAnim( stance, academy ) || jkx::IdleVariation( current ) ) {
		int idleTime = saved;
		jkx::ResetIdleTime( now, idleTime );
		if ( saved != idleTime ) {
			spawnArgs.SetInt( "idleTime", idleTime );
		}
		if ( !busy && ( hidden || !action ) && jkx::IdleVariation( current ) && !legs->IsDone( now ) &&
			 !idStr::Cmp( current, animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) ) ) {
			return current;
		}
		return NULL;
	}
	if ( !jkx::IdleDue( now, saved ) ) {
		return NULL;
	}
	const bool second = !idStr::Cmp( stance, "BOTH_STAND2" ) && jk2::RandomInteger( gameLocal.random, 2 ) != 0;
	// Outcast checks STAND4 instead of STAND5. Its shipped humanoid library
	// omits both STAND3IDLE1 and STAND4IDLE1, so PM_HasAnimation can fail.
	const char *clip =
		!academy && !idStr::Cmp( stance, "BOTH_STAND4" ) ? "BOTH_STAND4IDLE1" : jkx::IdleClip( stance, second );
	const int length = clip ? jkx::NominalAnimLength( animator, animator.GetAnim( clip ) ) : 0;
	if ( length <= 0 ) {
		return NULL;
	}
	spawnArgs.SetInt( "idleTime", now + length + jk2::RandomInteger( gameLocal.random, 2001 ) );
	return clip;
}
