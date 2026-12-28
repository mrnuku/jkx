// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "BinaryMover.h"
#include "MoverPolicy.h"
#include "MoverUse.h"

CLASS_DECLARATION( idMover_Binary, jkxBinaryMover )
EVENT( EV_Touch, jkxBinaryMover::Event_Touch )
EVENT( EV_TeamBlocked, jkxBinaryMover::Event_TeamBlocked )
EVENT( EV_ReachedPos, jkxBinaryMover::Event_Reached )
END_CLASS

jkxBinaryMover::~jkxBinaryMover( ) {
	delete trigger;
}

void jkxBinaryMover::Save( idSaveGame *savefile ) const {
	savefile->WriteClipModel( trigger );
}

void jkxBinaryMover::Restore( idRestoreGame *savefile ) {
	savefile->ReadClipModel( trigger );
	if ( trigger ) {
		trigger->Link( this, 255, pos1, mat3_identity );
	}
}

void jkxBinaryMover::Spawn( ) {
	jkx::InitMoverUse( *this );
	const bool		platform = !idStr::Icmp( spawnArgs.GetString( "source_classname" ), "func_plat" );
	const idBounds &bounds	 = GetPhysics( )->GetBounds( );
	const idVec3	size	 = bounds[ 1 ] - bounds[ 0 ];
	float			speed	 = spawnArgs.GetFloat( "speed", platform ? "200" : "40" );
	pos1					 = GetPhysics( )->GetOrigin( );
	pos2					 = pos1;
	if ( platform ) {
		// Raven reads wait but then fixes the platform delay to one second.
		wait   = 1.0f;
		damage = spawnArgs.GetFloat( "dmg", "2" );
		float height;
		if ( !spawnArgs.GetFloat( "height", "0", height ) ) {
			height = size.z - spawnArgs.GetFloat( "lip", "8" );
		}
		pos1.z -= height;
	} else {
		if ( speed == 0.0f ) {
			speed = 40.0f;
		}
		if ( wait == 0.0f ) {
			wait = 1.0f;
		}
		const idAngles angles	 = spawnArgs.GetAngles( "source_angles" );
		const idVec3   direction = angles == idAngles( 0, -1, 0 )	? idVec3( 0, 0, 1 )
								   : angles == idAngles( 0, -2, 0 ) ? idVec3( 0, 0, -1 )
																	: angles.ToForward( );
		pos2 += direction * jkx::ButtonDistance( direction.x, direction.y, direction.z, size.x, size.y, size.z,
												 spawnArgs.GetFloat( "lip", "4" ) );
		fl.takedamage = spawnArgs.GetInt( "health" ) != 0;
	}
	InitSpeed( pos1, pos2, speed, 0, 0 );
	SetMoverState( MOVER_POS1, gameLocal.time );
	if ( platform && !gameLocal.isClient && !spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		trigger = CreatePlatTrigger( );
	}
	UpdateVisuals( );
}

void jkxBinaryMover::Event_Touch( idEntity *other, trace_t *trace ) {
	if ( gameLocal.isClient || !other || !other->IsType( idActor::Type ) || IsUseInactive( ) ) {
		return;
	}
	if ( !idStr::Icmp( spawnArgs.GetString( "source_classname" ), "func_button" ) ) {
		if ( !fl.takedamage && moverState == MOVER_POS1 ) {
			Use_BinaryMover( other );
		}
		return;
	}
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const int				 delay	 = spawnArgs.GetInt( "delay_ms" );
	if ( moverState == MOVER_POS1 && trigger && trace && trace->c.id == trigger->GetId( ) &&
		 jkx::PlatReady( variant, delay, spawnArgs.GetInt( "last_move_time" ), gameLocal.time ) ) {
		Use_BinaryMover( other );
	} else if ( moverState == MOVER_POS2 && jkx::HoldPlatform( variant, delay, other->health ) ) {
		ReturnAfter( 1000 );
	}
}

void jkxBinaryMover::Event_Reached( ) {
	const bool platform = !idStr::Icmp( spawnArgs.GetString( "source_classname" ), "func_plat" );
	if ( !gameLocal.isClient && platform && moverState == MOVER_1TO2 ) {
		BecomeActive( TH_THINK );
	}
	Event_Reached_BinaryMover( );
}

void jkxBinaryMover::Think( ) {
	idMover_Binary::Think( );
	if ( gameLocal.isClient || !( thinkFlags & TH_THINK ) || spawnArgs.GetBool( "roff_active" ) ) {
		return;
	}
	if ( moverState != MOVER_POS2 ) {
		BecomeInactive( TH_THINK );
		return;
	}
	// A stationary rider can stay grounded without generating a new Collide
	// event. Touch_Plat delays descent while a living actor is on top.
	idEntity *riders[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds( this, GetPhysics( )->GetAbsBounds( ).Expand( CONTACT_EPSILON ),
														CONTENTS_BODY, riders, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *actor = riders[ i ];
		if ( actor->health > 0 && actor->IsType( idActor::Type ) &&
			 actor->GetPhysics( )->IsGroundEntity( entityNumber ) ) {
			Event_Touch( actor, NULL );
			return;
		}
	}
}

void jkxBinaryMover::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							 float damageScale, int location ) {
	if ( !gameLocal.isMultiplayer ) {
		idMover_Binary::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
		return;
	}
	// Both MP G_Damage paths use resting shootable movers immediately.
	// The health key selects the input, not a damage threshold.
	if ( !gameLocal.isClient && fl.takedamage && moverState == MOVER_POS1 && !IsUseInactive( ) ) {
		Use_BinaryMover( attacker );
	}
}

void jkxBinaryMover::Event_TeamBlocked( idEntity *part, idEntity *obstacle ) {
	if ( !gameLocal.isClient && !idStr::Icmp( spawnArgs.GetString( "source_classname" ), "func_plat" ) ) {
		BlockedDoor( obstacle );
	}
}
