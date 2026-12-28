// Copyright (C) 2026 JKX
#include "Fighter.h"
#include "Ground.h"

bool jkxMount::FighterFailureJK3MP( const rvVehiclePosition &seat, const trace_t &ground, bool alternate,
									bool finish ) {
	const int  removed		= spawnArgs.GetInt( "vehRemovedSurfaces" );
	const bool destructible = spawnArgs.GetBool( "veh_surfDestruction" );
	const bool shock		= spawnArgs.GetInt( "electrifyTime" ) >= gameLocal.time;
	if ( finish ? !destructible : !jkx::FighterDisabledJK3MP( health <= 0, shock, destructible, removed ) ) {
		return false;
	}
	const float modifier = MS2SEC( gameLocal.GetMSec( ) ) * 60.0f;
	if ( !removed ) {
		if ( health <= 0 ) {
			jkx::FighterDeathJK3( entityNumber, modifier, alternate, viewAngles.pitch, viewAngles.yaw,
								  viewAngles.roll );
		} else {
			viewAngles.roll = jkx::FighterNormalizeJK3( viewAngles.roll );
		}
		return true;
	}
	const bool suspended = jkx::FighterSuspendedJK3( spawnArgs.GetInt( "q3_spawnflags" ), seat.IsOccupied( ), speed,
													 seat.mInputCmd.forwardmove );
	if ( ground.fraction >= 0.1f && !suspended ) {
		// Broken craft test parity first, the opposite of the intact spiral.
		if ( entityNumber % 2 == 0 ) {
			viewAngles.pitch += modifier;
			if ( !alternate ) {
				viewAngles.pitch = Min( viewAngles.pitch, 60.0f );
			}
		} else if ( entityNumber % 3 == 0 ) {
			viewAngles.pitch -= modifier;
			if ( !alternate ) {
				viewAngles.pitch = Min( viewAngles.pitch, -60.0f );
			}
		}
	}
	// Any ground in the landing trace is fatal with a missing section,
	// even without a direct collision or a sufficiently level runway.
	if ( gameLocal.isServer && health > 0 && ground.fraction < 1.0f ) {
		idEntity *killer = ShipCrashKillerJK3MP( *this );
		Damage( killer, killer, vec3_zero, "damage_impact", 99999, INVALID_JOINT );
	}
	viewAngles.roll =
		jkx::FighterNormalizeJK3( viewAngles.roll + jkx::FighterSpinJK3MP( entityNumber, removed ) * modifier );
	return true;
}

static float FighterFaultRateJK3MP( const idDict &args, float speed, bool valid, bool pitch ) {
	const float maximum = args.GetFloat( "veh_speedMax" );
	const float rate	= args.GetFloat( pitch ? "veh_mousePitch" : "veh_mouseYaw" );
	const float fraction =
		jkx::FighterFaultScaleJK3MP( speed, maximum, args.GetBool( "veh_speedDependantTurning" ), valid );
	const float wave = idMath::Sin( MS2SEC( gameLocal.time ) ) + ( pitch ? 0.0f : 1.0f );
	return wave * MS2SEC( gameLocal.GetMSec( ) ) * 60.0f * ( rate ? rate * fraction : 1.0f );
}

void jkxMount::FighterNoseJK3MP( bool valid ) {
	const float nose = jkx::FighterNoseRateJK3MP( spawnArgs.GetInt( "vehDamageFlags" ) );
	if ( nose ) {
		viewAngles.pitch += nose * FighterFaultRateJK3MP( spawnArgs, speed, valid, true );
	}
}

void jkxMount::FighterMalfunctionJK3MP( bool landing, bool valid ) {
	if ( landing ) {
		fighterImpact.Zero( );
		return;
	}
	const float wings = jkx::FighterWingsJK3MP( spawnArgs.GetInt( "vehDamageFlags" ) );
	if ( wings ) {
		viewAngles.roll += wings * FighterFaultRateJK3MP( spawnArgs, speed, valid, false );
	}
	const float modifier = MS2SEC( gameLocal.GetMSec( ) ) * 60.0f;
	jkx::FighterDecayJK3MP( viewAngles.pitch, fighterImpact.pitch, modifier, true );
	jkx::FighterDecayJK3MP( viewAngles.roll, fighterImpact.roll, modifier, false );
}

void jkxMount::ProcessFighterJK3MP( const rvVehiclePosition &seat, const trace_t &ground, bool inSpace,
									idVec3 &velocity, int &gravity ) {
	const bool occupied = seat.IsOccupied( );
	const int  now		= gameLocal.time;
	gravity				= jkx::FighterInitialGravityJK3MP( occupied, spawnArgs.GetInt( "veh_gravity" ), gravity );
	if ( jkx::FighterDroppingJK3( now, spawnArgs.GetInt( "vehDropUntil" ) ) ) {
		speed	= 0.0f;
		gravity = 800;
		return;
	}
	const float modifier  = MS2SEC( gameLocal.GetMSec( ) ) * 60.0f;
	const float increment = spawnArgs.GetFloat( "veh_acceleration" ) * modifier;
	const bool	valid	  = jkx::FighterGroundJK3( ground.fraction, ground.c.normal.z );
	const bool	broken	  = spawnArgs.GetInt( "vehRemovedSurfaces" ) != 0;
	const int	up		  = occupied && !broken && health > 0 ? seat.mInputCmd.upmove : 0;
	int			forward	  = occupied ? seat.mInputCmd.forwardmove : 0;
	if ( jkx::FighterVerticalJK3( occupied, valid, speed, forward, up, ground.fraction ) ) {
		if ( gameLocal.isServer && up > 0 && velocity.z <= 0.0f && spawnArgs.FindKey( "snd_soundTakeOff" ) ) {
			StartSound( "snd_soundTakeOff", SND_CHANNEL_ANY, 0, true, NULL );
		}
		jkx::FighterLiftJK3( speed, viewAngles.pitch, velocity.z, ground.fraction, up, increment, modifier );
		return;
	}
	// Fighter boost forces forward throttle and doubles acceleration. The
	// exhaust tag loop in the MP release has no effect call on either side.
	const float turbo = spawnArgs.GetFloat( "veh_turboSpeed" );
	if ( jkx::GroundBoostJK3MP( now, turboTime, spawnArgs.GetInt( "veh_turboRecharge" ), turbo, up > 0, occupied ) ) {
		turboTime = now + spawnArgs.GetInt( "veh_turboDuration" );
		if ( gameLocal.isServer && spawnArgs.FindKey( "snd_soundTurbo" ) ) {
			StartSound( "snd_soundTurbo", SND_CHANNEL_ANY, 0, true, NULL );
		}
	}
	const bool boosting = now < turboTime;
	if ( boosting ) {
		forward = 127;
	}
	const float acceleration = boosting ? increment * 2.0f : increment;
	const float maximum		 = jkx::FighterEngineLimitJK3MP( boosting ? turbo : spawnArgs.GetFloat( "veh_speedMax" ),
															 spawnArgs.GetInt( "vehDamageFlags" ) );
	const float minimum		 = spawnArgs.GetFloat( "veh_speedMin" );
	const float idle		 = spawnArgs.GetFloat( "veh_speedIdle" );
	const bool	damaged		 = broken || spawnArgs.GetInt( "electrifyTime" ) >= now;
	const bool	suspended = jkx::FighterSuspendedJK3( spawnArgs.GetInt( "q3_spawnflags" ), occupied, speed, forward );
	if ( damaged ) {
		speed += acceleration;
	} else if ( suspended ) {
		speed = 0.0f;
	} else if ( ( occupied || speed <= 0.0f ) &&
				jkx::FighterThrottleReadyJK3( ground.fraction, physicsObj.OnGround( ), speed, forward, up ) ) {
		// When the pilot bails out in forward flight the throttle stays locked.
		speed = jkx::FighterThrottleJK3(
			speed, forward, up, acceleration, spawnArgs.GetFloat( "veh_decelIdle" ) * modifier,
			spawnArgs.GetFloat( "veh_accelIdle" ) * modifier, idle, minimum, spawnArgs.GetFloat( "veh_braking" ),
			spawnArgs.GetBool( "veh_throttleSticks" ), valid );
	}
	const float	 percent   = spawnArgs.GetFloat( "veh_strafePerc" );
	const bool	 canStrafe = occupied && percent != 0.0f && !damaged && ( !valid || speed > 200.0f );
	const idVec3 right	   = -idAngles( 0, viewAngles.yaw, 0 ).ToMat3( )[ 1 ];
	const int	 oldTime   = spawnArgs.GetInt( "fighterStrafe" );
	int			 timer	   = oldTime;
	velocity += right * jkx::FighterStrafeJK3( timer, canStrafe ? seat.mInputCmd.rightmove : 0, velocity * right,
											   percent * maximum * 5.0f, modifier );
	if ( oldTime != timer ) {
		spawnArgs.SetInt( "fighterStrafe", timer );
	}
	speed			 = idMath::ClampFloat( minimum, maximum, speed );
	const float dive = viewAngles.pitch * 0.1f;
	if ( gameLocal.isServer && dive > 10.0f && !inSpace ) {
		speed = jkx::FighterDecrementJK3( dive, modifier * 10.0f, speed );
	}
	gravity = jkx::FighterDescentJK3( gameLocal.isServer, damaged, entityNumber, suspended, gravity, inSpace, valid,
									  speed, idle, up, velocity.z );
}
