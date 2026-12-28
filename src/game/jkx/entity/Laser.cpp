// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../mp/DamageContact.h"
#include "../sp/vehicle/Emplaced.h"
#include "Laser.h"
#include "../common/entity/LaserPolicy.h"
#include "MapShooterPolicy.h"
#include "TargetPolicy.h"

static const idEventDef EV_LaserStart( "<jkxLaserStart>" );
static const idEventDef EV_LaserPulse( "<jkxLaserPulse>" );

CLASS_DECLARATION( idBeam, jkxLaser )
EVENT( EV_LaserStart, jkxLaser::Event_Start )
EVENT( EV_LaserPulse, jkxLaser::Event_Pulse )
EVENT( EV_Activate, jkxLaser::Event_Use )
END_CLASS

void jkxLaser::Spawn( ) {
	// CG_Beam uses a fixed cross section even when viewed down the ray.
	// Keep idBeam's visibility, saved endpoint and snapshot transport.
	SetModel( "_HEXBEAM" );
	if ( gameLocal.isClient ) {
		return;
	}
	if ( GetGameTitle( ) == jkx::TITLE_UNSET || ( !gameLocal.isMultiplayer && TargetExcludedOnSkill( spawnArgs ) ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	// SP_target_laser waits until other entities exist before linking
	// the aim target or installing its use handler.
	PostEventMS( &EV_LaserStart, jkx::TARGET_FRAME_TIME );
}

void jkxLaser::Save( idSaveGame *savefile ) const {
	enemy.Save( savefile );
	activator.Save( savefile );
	savefile->WriteVec3( movedir );
	savefile->WriteBool( ready );
	savefile->WriteBool( enabled );
}

void jkxLaser::Restore( idRestoreGame *savefile ) {
	// The native event queue owns the pending link or pulse deadline.
	enemy.Restore( savefile );
	activator.Restore( savefile );
	savefile->ReadVec3( movedir );
	savefile->ReadBool( ready );
	savefile->ReadBool( enabled );
}

void jkxLaser::WriteToSnapshot( idBitMsgDelta &msg ) const {
	idBeam::WriteToSnapshot( msg );
	msg.WriteBits( IsHidden( ), 1 );
}

void jkxLaser::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	idBeam::ReadFromSnapshot( msg );
	const bool hidden = msg.ReadBits( 1 ) != 0;
	if ( hidden != IsHidden( ) ) {
		if ( hidden ) {
			Hide( );
		} else {
			Show( );
		}
	}
}

void jkxLaser::Event_Start( ) {
	const char *name = spawnArgs.GetString( "source_target" );
	if ( name[ 0 ] ) {
		// G_Find takes the first match, unlike G_PickTarget.
		idEntity *target = NULL;
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *other = gameLocal.entities[ i ];
			if ( other && other->GetInstance( ) == GetInstance( ) &&
				 !idStr::Icmp( name, other->spawnArgs.GetString( "source_targetname" ) ) ) {
				target = other;
				break;
			}
		}
		if ( !target ) {
			idVec3 aim;
			if ( spawnArgs.GetVector( "laser_aim", "0 0 0", aim ) ) {
				movedir = aim - GetPhysics( )->GetOrigin( );
				movedir.Normalize( );
			} else {
				gameLocal.Warning( "target_laser '%s': bad target '%s'", GetName( ), name );
			}
		} else if ( gameLocal.isMultiplayer ) {
			enemy = target;
		} else {
			// Campaign G_SetEnemy rejects notarget. Academy tracks the
			// controller of an occupied gun instead of the mount itself.
			if ( GetGameTitle( ) == jkx::GAME_JK3 && target->IsType( jkxEmplaced::Type ) ) {
				rvVehiclePosition *seat = static_cast<jkxEmplaced *>( target )->GetPosition( 0 );
				target					= seat ? seat->GetDriver( ) : NULL;
			}
			if ( target && !target->fl.notarget ) {
				enemy = target;
			}
		}
	} else {
		const idAngles angles	= spawnArgs.GetAngles( "source_angles" );
		const int	   vertical = jkx::ShooterVertical( angles.pitch, angles.yaw, angles.roll );
		movedir					= vertical ? idVec3( 0, 0, vertical ) : angles.ToForward( );
	}
	ready = true;
	SetEnabled( ( spawnArgs.GetInt( "spawnflags" ) & 1 ) != 0 );
}

void jkxLaser::Event_Use( idEntity *actor ) {
	if ( !ready || gameLocal.isClient || IsUseInactive( ) ) {
		return;
	}
	if ( !gameLocal.isMultiplayer ) {
		const idStr callback = spawnArgs.GetString( "function" );
		if ( !callback.IsEmpty( ) ) {
			const function_t *function = FindTargetScript( callback, *this );
			if ( function ) {
				RunTargetScript( function, this, callback, *this );
			}
		}
	}
	activator = actor;
	SetEnabled( !enabled );
}

void jkxLaser::SetEnabled( bool active ) {
	enabled = active;
	CancelEvents( &EV_LaserPulse );
	if ( !active ) {
		Hide( );
		return;
	}
	if ( !activator.GetEntity( ) ) {
		activator = this;
	}
	Event_Pulse( );
}

void jkxLaser::Event_Pulse( ) {
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idEntity	*target = enemy.GetEntity( );
	if ( target && target->GetInstance( ) == GetInstance( ) ) {
		movedir = target->GetPhysics( )->GetAbsBounds( ).GetCenter( ) - origin;
		movedir.Normalize( );
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, origin, origin + movedir * jkx::LASER_RANGE,
						  CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_CORPSE, this );
	SetBeamTarget( trace.endpos );
	if ( trace.endpos == origin ) {
		Hide( );
	} else if ( IsHidden( ) ) {
		Show( );
	}
	// Damage can fire a target chain that turns this emitter off again.
	PostEventMS( &EV_LaserPulse, jkx::TARGET_FRAME_TIME );
	if ( jkx::LaserHit( trace.fraction, trace.c.entityNum, ENTITYNUM_MAX_NORMAL ) ) {
		idEntity *victim = gameLocal.entities[ trace.c.entityNum ];
		if ( victim ) {
			idEntity *attacker = activator.GetEntity( );
			const int damage   = jkx::LaserDamage( spawnArgs.GetInt( "dmg" ) );
			jkx::DamageAtContactMP( *victim, this, attacker ? attacker : this, movedir, "damage_target_laser", damage,
									INVALID_JOINT, trace.endpos );
		}
	}
}
