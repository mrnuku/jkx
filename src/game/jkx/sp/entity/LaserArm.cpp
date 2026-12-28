// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../weapon/SaberBlade.h"
#include "LaserArm.h"
#include "../../entity/LaserArmPolicy.h"

static const idEventDef EV_LaserArmStart( "<jkxLaserArmStart>" );
static const idEventDef EV_LaserArmFire( "<jkxLaserArmFire>" );

CLASS_DECLARATION( idEntity, jkxLaserArm )
EVENT( EV_LaserArmStart, jkxLaserArm::Event_Start )
EVENT( EV_LaserArmFire, jkxLaserArm::Event_Fire )
EVENT( EV_Activate, jkxLaserArm::Event_Use )
END_CLASS

jkxLaserArm::~jkxLaserArm( ) {
	if ( gameLocal.GameState( ) == GAMESTATE_ACTIVE ) {
		if ( arm.GetEntity( ) ) {
			arm.GetEntity( )->PostEventMS( &EV_Remove, 0 );
		}
		if ( head.GetEntity( ) ) {
			head.GetEntity( )->PostEventMS( &EV_Remove, 0 );
		}
	}
}

void jkxLaserArm::Spawn( ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET || TargetExcludedOnSkill( spawnArgs ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	PostEventMS( &EV_LaserArmStart, jkx::TARGET_FRAME_TIME );
}

void jkxLaserArm::Save( idSaveGame *savefile ) const {
	arm.Save( savefile );
	head.Save( savefile );
	activator.Save( savefile );
	savefile->WriteAngles( armAngles );
	savefile->WriteAngles( headAngles );
	savefile->WriteInt( attackDebounceTime );
}

void jkxLaserArm::Restore( idRestoreGame *savefile ) {
	arm.Restore( savefile );
	head.Restore( savefile );
	activator.Restore( savefile );
	savefile->ReadAngles( armAngles );
	savefile->ReadAngles( headAngles );
	savefile->ReadInt( attackDebounceTime );
}

void jkxLaserArm::Event_Start( ) {
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	armAngles			= spawnArgs.GetAngles( "source_angles" );
	headAngles			= armAngles;
	SetAxis( armAngles.ToMat3( ) );
	const char *target = spawnArgs.GetString( "source_target" );
	if ( target[ 0 ] ) {
		idVec3 aim;
		bool   found = spawnArgs.GetVector( "laser_aim", "0 0 0", aim );
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *other = gameLocal.entities[ i ];
			if ( other && other->GetInstance( ) == GetInstance( ) &&
				 !idStr::Icmp( target, other->spawnArgs.GetString( "source_targetname" ) ) ) {
				aim = other->IsType( idActor::Type ) ? jkx::OutcastActorOrigin( static_cast<const idActor &>( *other ) )
													 : other->GetPhysics( )->GetOrigin( );
				found = true;
				break;
			}
		}
		if ( found ) {
			const idAngles angles = ( aim - origin ).ToAngles( );
			armAngles.yaw		  = angles.yaw;
			headAngles.yaw		  = angles.yaw;
			headAngles.pitch	  = angles.pitch;
		} else {
			gameLocal.Warning( "misc_laser_arm '%s': bad target '%s'", GetName( ), target );
		}
	}
	headAngles.pitch = jkx::LaserHeadPitch( headAngles.pitch );

	idDict args;
	args.SetInt( "instance", GetInstance( ) );
	args.Set( "title", jkx::GameTitleName( GetGameTitle( ) ) );
	args.SetVector( "origin", origin );
	arm = gameLocal.SpawnEntityDef( "laser_arm_segment", &args );
	// Raven positions the arm at the base but never positions the head.
	// With bolt_head_to_arm disabled, its G_Spawn origin stays at zero.
	args.SetVector( "origin", vec3_origin );
	head = gameLocal.SpawnEntityDef( "laser_arm_head", &args );
	if ( !arm.GetEntity( ) || !head.GetEntity( ) ) {
		gameLocal.Warning( "misc_laser_arm '%s': missing part", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	arm.GetEntity( )->SetAxis( armAngles.ToMat3( ) );
	head.GetEntity( )->GetPhysics( )->SetContents( CONTENTS_BODY );
	PostEventMS( &EV_LaserArmFire, jkx::TARGET_FRAME_TIME );
}

void jkxLaserArm::Event_Use( idEntity *actor ) {
	if ( !arm.GetEntity( ) || !head.GetEntity( ) || IsUseInactive( ) ) {
		return;
	}
	activator		  = actor;
	const int	count = spawnArgs.GetInt( "count" );
	const float speed = jkx::LaserArmStep( spawnArgs.GetFloat( "speed" ) );
	if ( jkx::LaserArmTurn( count, speed, armAngles.yaw, headAngles.pitch ) ) {
		if ( count == 1 || count == 2 ) {
			arm.GetEntity( )->SetAxis( armAngles.ToMat3( ) );
		}
	} else {
		attackDebounceTime = jkx::LaserArmDeadline( gameLocal.time, spawnArgs.GetFloat( "wait" ) );
	}
}

void jkxLaserArm::Event_Fire( ) {
	idEntity *emitter = head.GetEntity( );
	if ( !emitter ) {
		return;
	}
	// The head keeps tracing on idle frames. Both client drawing calls
	// are disabled, and only the active fire window deals damage.
	PostEventMS( &EV_LaserArmFire, jkx::TARGET_FRAME_TIME );
	const idVec3 forward = headAngles.ToForward( );
	const idVec3 start	 = emitter->GetPhysics( )->GetOrigin( ) + 20.0f * forward;
	trace_t		 trace;
	gameLocal.TracePoint( emitter, trace, start, start + 4096.0f * forward,
						  MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE | CONTENTS_PROJECTILECLIP, NULL );
	const int damage = jkx::LaserArmDamage( gameLocal.time, attackDebounceTime, spawnArgs.GetInt( "dmg" ) );
	if ( damage && trace.fraction < 1.0f && trace.c.entityNum >= 0 && trace.c.entityNum < ENTITYNUM_MAX_NORMAL ) {
		idEntity *victim = gameLocal.entities[ trace.c.entityNum ];
		if ( victim && victim->fl.takedamage ) {
			victim->Damage( emitter, activator.GetEntity( ), forward, "damage_laser_arm", damage, INVALID_JOINT );
		}
	}
}
