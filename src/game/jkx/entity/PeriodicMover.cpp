// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "PeriodicMover.h"
#include "MoverPolicy.h"
#include "MoverUse.h"
#include "../script/Motion.h"
#include "../jk3mp/BrushDamage.h"
#include "../jk3mp/entity/AsteroidPolicy.h"
#include "../mp/Breakable.h"
#include "../mp/BrushExplosion.h"

const idEventDef EV_BreakRotating( "<jkxBreakRotating>", "E" );

CLASS_DECLARATION( idMover_Periodic, jkxPeriodicMover )
EVENT( EV_Activate, jkxPeriodicMover::Event_Activate )
EVENT( EV_Touch, jkxPeriodicMover::Event_Touch )
EVENT( EV_TeamBlocked, jkxPeriodicMover::Event_TeamBlocked )
EVENT( EV_PartBlocked, jkxPeriodicMover::Event_PartBlocked )
EVENT( EV_BreakRotating, jkxPeriodicMover::Event_Break )
END_CLASS

namespace jkx {
static const extrapolation_t sineMove = extrapolation_t( EXTRAPOLATION_DECELSINE | EXTRAPOLATION_NOSTOP );

}

void jkxPeriodicMover::Spawn( ) {
	jkx::InitMoverUse( *this );
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	physicsObj.SetSelf( this );
	physicsObj.SetClipModel( new idClipModel( GetPhysics( )->GetClipModel( ) ), 1.0f );
	physicsObj.SetOrigin( origin );
	physicsObj.SetAxis( mat3_identity );
	physicsObj.SetClipMask( MASK_SOLID );
	physicsObj.SetPusher( 0 );
	SetPhysics( &physicsObj );
	const char *type  = spawnArgs.GetString( "source_classname" );
	const int	flags = spawnArgs.GetInt( "source_spawnflags" );
	damage			  = spawnArgs.GetFloat( "dmg", "2" );
	if ( !idStr::Icmp( type, "func_rotating" ) ) {
		const bool academyMP = gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3;
		damage				 = spawnArgs.GetFloat( "dmg" );
		if ( !damage ) {
			damage = academyMP && ( flags & 16 ) ? 10000 : 2;
		}
		breakableRotor = academyMP && health > 0;
		fl.takedamage  = breakableRotor;
		Rotate( jkx::RotationStarts( gameLocal.isMultiplayer, flags ) );
	} else if ( !idStr::Icmp( type, "func_bobbing" ) ) {
		spawnArgs.SetVector( "bob_origin", origin );
		Bob( jkx::BobStarts( gameLocal.isMultiplayer, flags ), true );
	} else {
		Pendulum( );
	}
}

float jkxPeriodicMover::RadarRadiusJK3MP( ) const {
	if ( IsHidden( ) || GetGameTitle( ) != jkx::GAME_JK3 || !( spawnArgs.GetInt( "source_spawnflags" ) & 2 ) ||
		 idStr::Icmp( spawnArgs.GetString( "source_classname" ), "func_rotating" ) ) {
		return 0;
	}
	const idBounds &bounds = physicsObj.GetBounds( );
	return ( bounds[ 1 ] - bounds[ 0 ] ).Length( ) * 0.5f;
}

idVec3 jkxPeriodicMover::RadarOriginJK3MP( int time ) const {
	if ( !GetBindMaster( ) && physicsObj.GetLinearExtrapolationType( ) == EXTRAPOLATION_DECELSINE ) {
		return physicsObj.SampleLinearExtrapolation( time );
	}
	return physicsObj.GetOrigin( );
}

void jkxPeriodicMover::LaunchAsteroid( const idVec3 &start, const idVec3 &end, int duration, const idAngles &angles,
									   const idAngles &spin ) {
	if ( gameLocal.isClient || !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	if ( duration <= 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	asteroid		= true;
	asteroidMaximum = Max( 0, health );
	fl.neverDormant = true;
	// Q3_Lerp2Origin starts a new mover with alt_fire clear. SetMoverState
	// therefore selects TR_NONLINEAR_STOP, a single quarter sine without
	// the repetition of a bobber. The independent spin never slows down.
	physicsObj.SetOrigin( start );
	physicsObj.SetLinearExtrapolation( EXTRAPOLATION_DECELSINE, gameLocal.time, duration, start,
									   ( end - start ) * jkx::SineScale( duration, idMath::SQRT_1OVER2 ), vec3_origin );
	// Discard the template's level-relative rotation before linking the initial pose.
	physicsObj.SetAngularExtrapolation( EXTRAPOLATION_NONE, gameLocal.time, 0, angles, ang_zero, ang_zero );
	physicsObj.SetAxis( angles.ToMat3( ) );
	physicsObj.SetAngularExtrapolation( extrapolation_t( EXTRAPOLATION_LINEAR | EXTRAPOLATION_NOSTOP ), gameLocal.time,
										0, angles, spin, ang_zero );
	UpdateVisuals( );
	// The field frees a clone at its original deadline even after blocked moves.
	PostEventMS( &EV_Remove, duration );
}

void jkxPeriodicMover::SendAsteroidHealthJK3MP( int clientNum ) const {
	if ( !gameLocal.isServer || !asteroid || !asteroidMaximum || GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	// asteroid_field_think copies the template's remaining health at
	// launch. Its definition can no longer supply the correct maximum.
	byte	 buffer[ 24 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	if ( clientNum >= 0 ) {
		// ServerApplySnapshot already checked instance, spawn ID and PVS.
		msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
		msg.WriteLong( gameLocal.GetSpawnId( this ) );
		msg.WriteByte( EVENT_ASTEROID_HEALTH );
		msg.WriteLong( gameLocal.time );
		msg.WriteBits( 8, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	}
	msg.WriteLong( Max( health, 0 ) );
	msg.WriteLong( asteroidMaximum );
	if ( clientNum >= 0 ) {
		networkSystem->ServerSendReliableMessage( clientNum, msg );
	} else {
		ServerSendInstanceEvent( EVENT_ASTEROID_HEALTH, &msg, false, -1 );
	}
}

bool jkxPeriodicMover::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event != EVENT_ASTEROID_HEALTH ) {
		return idMover_Periodic::ClientReceiveEvent( event, time, msg );
	}
	if ( gameLocal.isClient && GetGameTitle( ) == jkx::GAME_JK3 && msg.GetRemainingReadBits( ) == 64 ) {
		const int current = msg.ReadLong( );
		const int maximum = msg.ReadLong( );
		if ( jkx::AsteroidHealthJK3MP( time, asteroidHealthTime, current, maximum ) ) {
			asteroidHealthTime = time;
			asteroidMaximum	   = maximum;
			health			   = current;
		}
	}
	return true;
}

bool jkxPeriodicMover::ClientStale( ) {
	asteroidMaximum = 0;
	return idMover_Periodic::ClientStale( );
}

void jkxPeriodicMover::Rotate( bool moving ) {
	idAngles delta;
	if ( !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 ||
		 !spawnArgs.GetAngles( "spinangles", "0 0 0", delta ) ) {
		delta.Zero( );
		const float speed													= spawnArgs.GetFloat( "speed" );
		delta[ jkx::RotateAxis( spawnArgs.GetInt( "source_spawnflags" ) ) ] = speed ? speed : 100.0f;
	}
	// func_rotating_use only changes trajectory type. It never rebases
	// trTime or trBase when turning the fan off and on again.
	const extrapolation_t type =
		moving ? extrapolation_t( EXTRAPOLATION_LINEAR | EXTRAPOLATION_NOSTOP ) : EXTRAPOLATION_NONE;
	physicsObj.SetAngularExtrapolation( type, 0, 0, ang_zero, delta, ang_zero );
}

void jkxPeriodicMover::Bob( bool moving, bool initial ) {
	const int	 quarter = jkx::SineQuarter( SEC2MS( spawnArgs.GetFloat( "speed", "4" ) ) );
	const int	 period	 = 4 * quarter;
	const float	 phase	 = spawnArgs.GetFloat( "phase" );
	const idVec3 origin	 = spawnArgs.GetVector( "bob_origin" );
	idVec3		 delta	 = vec3_origin;
	delta[ jkx::BobAxis( spawnArgs.GetInt( "source_spawnflags" ) ) ] = spawnArgs.GetFloat( "height", "32" );
	if ( !moving ) {
		// START_OFF places the brush at positive phase. Pausing an active
		// bob instead preserves its current position and elapsed phase.
		const int elapsed = initial ? int( period * phase ) : gameLocal.time - spawnArgs.GetInt( "bob_epoch" );
		spawnArgs.SetInt( "bob_elapsed", elapsed );
		const idVec3 position =
			initial ? origin + delta * idMath::Sin( phase * idMath::TWO_PI ) : physicsObj.GetOrigin( );
		physicsObj.SetLinearExtrapolation( EXTRAPOLATION_NONE, 0, 0, position, vec3_origin, vec3_origin );
		if ( initial ) {
			physicsObj.SetOrigin( position );
		}
		return;
	}
	const int epoch = initial ? int( period * phase ) : gameLocal.time - spawnArgs.GetInt( "bob_elapsed" );
	const int start = jkx::SineEpoch( epoch, period, gameLocal.time );
	spawnArgs.SetInt( "bob_epoch", start );
	// idExtrapolate reaches the positive peak at duration, one quarter of
	// Raven's period. Cancel the SDK's distance factor so height stays in units.
	physicsObj.SetLinearExtrapolation( jkx::sineMove, start, quarter, origin,
									   delta * jkx::SineScale( quarter, idMath::SQRT_1OVER2 ), vec3_origin );
}

void jkxPeriodicMover::Pendulum( ) {
	const float	   length  = Max( 8.0f, idMath::Fabs( physicsObj.GetBounds( )[ 0 ].z ) );
	const float	   gravity = -gameLocal.GetGravity( ).z;
	const idAngles angles  = spawnArgs.GetAngles( "source_angles" );
	if ( gravity <= 0 ) {
		physicsObj.SetAxis( angles.ToMat3( ) );
		return;
	}
	const float	   frequency = idMath::Sqrt( gravity / ( 3.0f * length ) ) / idMath::TWO_PI;
	const int	   quarter	 = jkx::SineQuarter( int( 1000.0f / frequency ) );
	const int	   period	 = 4 * quarter;
	const int	   epoch	 = int( period * spawnArgs.GetFloat( "phase" ) );
	const idAngles delta( 0, 0, spawnArgs.GetFloat( "speed", "30" ) * jkx::SineScale( quarter, idMath::SQRT_1OVER2 ) );
	physicsObj.SetAngularExtrapolation( jkx::sineMove, jkx::SineEpoch( epoch, period, gameLocal.time ), quarter, angles,
										delta, ang_zero );
}

void jkxPeriodicMover::Event_Activate( idEntity *activator ) {
	if ( gameLocal.isClient || IsUseInactive( ) ) {
		return;
	}
	const char *type = spawnArgs.GetString( "source_classname" );
	if ( gameLocal.isMultiplayer ) {
		// Academy defines func_rotating_use but never installs it. Only a
		// breakable rotor retains the funcBBrushUse handler here.
		if ( breakableRotor && !IsHidden( ) ) {
			if ( spawnArgs.GetInt( "source_spawnflags" ) & 64 ) {
				ActivateNamedTargets( spawnArgs.GetString( "source_target" ), GetName( ), activator );
			} else {
				// A repeated use can replace the pending think and attacker.
				CancelEvents( &EV_BreakRotating );
				Killed( this, activator, health, vec3_origin, INVALID_JOINT );
			}
		}
		return;
	}
	if ( !spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		return;
	}
	if ( !idStr::Icmp( type, "func_rotating" ) ) {
		const bool start = physicsObj.GetAngularExtrapolationType( ) == EXTRAPOLATION_NONE;
		Rotate( start );
		StartSound( start ? "snd_open" : "snd_opened", SND_CHANNEL_BODY, 0, false, NULL );
		if ( start ) {
			StartSound( "snd_move", SND_CHANNEL_BODY2, SSF_LOOPING, false, NULL );
		} else {
			StopSound( SND_CHANNEL_BODY2, false );
		}
	} else if ( !idStr::Icmp( type, "func_bobbing" ) && ( spawnArgs.GetInt( "source_spawnflags" ) & 4 ) ) {
		Bob( physicsObj.GetLinearExtrapolationType( ) == EXTRAPOLATION_NONE, false );
	}
}

bool jkxPeriodicMover::ImpactInsteadOfPush( ) const {
	return !idStr::Icmp( spawnArgs.GetString( "source_classname" ), "func_rotating" ) &&
		   physicsObj.GetAngularExtrapolationType( ) != EXTRAPOLATION_NONE &&
		   jkx::RotationImpact( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ),
								spawnArgs.GetInt( "source_spawnflags" ) );
}

void jkxPeriodicMover::Event_Touch( idEntity *other, trace_t *trace ) {
	if ( !gameLocal.isMultiplayer && other && other->IsType( idActor::Type ) && ImpactInsteadOfPush( ) ) {
		const idSoundShader *crackle =
			declManager->FindSound( GetGameTitle( ) == jkx::GAME_JK3 ? "sound/jk3/effects/energy_crackle.wav"
																	 : "sound/jk2/effects/energy_crackle.wav",
									false );
		if ( crackle ) {
			other->StartSoundShader( crackle, SND_CHANNEL_BODY, 0, false, NULL );
		}
		other->Damage( this, this, vec3_origin, "damage_rotating_touch", 1.0f, INVALID_JOINT );
	}
}

bool jkxPeriodicMover::CrushBlocker( idEntity *obstacle ) {
	const bool impact = ImpactInsteadOfPush( );
	if ( !gameLocal.isMultiplayer ) {
		if ( impact ) {
			Event_Touch( obstacle, NULL );
		}
		return impact;
	}
	// MP G_MoverPush lets sinusoidal movers crush trapped actors and
	// continue. A normal rotor, on the other hand, can still be stopped.
	if ( !impact && physicsObj.GetLinearExtrapolationType( ) != jkx::sineMove &&
		 physicsObj.GetAngularExtrapolationType( ) != jkx::sineMove ) {
		return false;
	}
	if ( !gameLocal.isClient ) {
		obstacle->Damage( this, this, vec3_origin, "damage_mover_crush", impact ? damage : 99999.0f, INVALID_JOINT );
	}
	return true;
}

void jkxPeriodicMover::Event_TeamBlocked( idEntity *part, idEntity *obstacle ) {
	// Ordinary periodic movers have no blocked callback. Q3_Lerp2Origin
	// installs Blocked_Mover on a damaging asteroid after the team rollback.
	if ( asteroid ) {
		jkx::BlockedMover( *this, obstacle, damage );
	}
}

void jkxPeriodicMover::Event_PartBlocked( idEntity *obstacle ) {
	// Contact damage is decided before committing the push.
}

void jkxPeriodicMover::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							   float damageScale, int location ) {
	// SP_func_rotating clears the flags while calling SP_func_breakable.
	// Rotation axes and radar flags must not become brush damage filters.
	if ( gameLocal.isClient || !fl.takedamage || !jkx::BrushDamageAllowed( damageDefName, false, attacker ) ) {
		return;
	}
	if ( jkx::ProtectedBrush( *this, attacker ) ) {
		return;
	}
	const int					  before = health;
	idEntityPtr<jkxPeriodicMover> self( this );
	idMover_Periodic::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	if ( self.GetEntity( ) && asteroid && health != before ) {
		SendAsteroidHealthJK3MP( -1 );
	}
}

bool jkxPeriodicMover::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	return jkx::BrushPain( *this, attacker, painDebounceTime );
}

void jkxPeriodicMover::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( gameLocal.isClient || !breakableRotor || IsHidden( ) ) {
		return;
	}
	fl.takedamage	= false;
	const int delay =
		jkx::BrushBreakDelay( true, false, 0, spawnArgs.GetFloat( "delay", spawnArgs.GetString( "openWait" ) ) );
	if ( delay > 0 ) {
		PostEventMS( &EV_BreakRotating, delay, attacker );
	} else {
		Event_Break( attacker );
	}
}

void jkxPeriodicMover::Event_Break( idEntity *attacker ) {
	const idVec3 origin = physicsObj.GetAbsBounds( ).GetCenter( );
	physicsObj.SetContents( 0 );
	physicsObj.DisableClip( );
	Hide( );
	const char *target = spawnArgs.GetString( "source_target" );
	if ( target[ 0 ] && attacker ) {
		idEntityPtr<idEntity> source( this );
		ActivateNamedTargets( target, GetName( ), attacker );
		if ( !source.GetEntity( ) ) {
			return;
		}
	}
	jkx::BrushDeathEffects( *this, origin, spawnArgs.GetInt( "source_spawnflags" ) );
	PostEventMS( &EV_Remove, 50 );
}
