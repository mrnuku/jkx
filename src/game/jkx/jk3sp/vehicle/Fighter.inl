// Copyright (C) 2026 JKX
#include "../../jk3/vehicle/Fighter.h"

// FighterNPC.c runs after orientation. Unlike arena fighters the campaign
// has neither a hyperspace command override nor a takeoff sound here.
void jkxMount::ProcessFighterJK3SP( const rvVehiclePosition &seat, const trace_t &ground, bool inSpace,
									idVec3 &velocity, int &gravity ) {
	const int  now		= gameLocal.time;
	const bool occupied = seat.IsOccupied( );
	// ClientThink_real runs after the vehicle callback. BG_FighterUpdate
	// clears SVF_CUSTOM_GRAVITY for an empty craft, restoring world gravity
	// (or zero in a space trigger), including after a drop or suspension.
	const int worldGravity = inSpace ? 0 : gravity;
	if ( jkx::FighterDroppingJK3( now, spawnArgs.GetInt( "vehDropUntil" ) ) ) {
		speed	= 0.0f;
		gravity = occupied ? 800 : worldGravity;
		return;
	}
	// BG_FighterUpdate removes gravity before the vertical command early return.
	if ( occupied ) {
		gravity = 0;
	}
	const int	up		  = occupied ? seat.mInputCmd.upmove : 0;
	int			forward	  = occupied ? seat.mInputCmd.forwardmove : 0;
	const float modifier  = MS2SEC( gameLocal.GetMSec( ) ) * 60.0f;
	float		increment = spawnArgs.GetFloat( "veh_acceleration" ) * modifier;
	const bool	valid	  = jkx::FighterGroundJK3( ground.fraction, ground.c.normal.z );
	if ( jkx::FighterVerticalJK3( occupied, valid, speed, forward, up, ground.fraction ) ) {
		jkx::FighterLiftJK3( speed, viewAngles.pitch, velocity.z, ground.fraction, up, increment, modifier );
		return;
	}
	const float turboSpeed = spawnArgs.GetFloat( "veh_turboSpeed" );
	if ( up > 0 && turboSpeed && now - turboTime > spawnArgs.GetInt( "veh_turboRecharge" ) ) {
		turboTime = now + spawnArgs.GetInt( "veh_turboDuration" );
		if ( spawnArgs.FindKey( "fx_turboStart" ) ) {
			for ( int i = 1; i <= 4; ++i ) {
				idVec3 port;
				if ( !TagPoint( va( "exhaust%d", i ), port ) ) {
					break;
				}
				PlayEffect( "fx_turboStart", renderEntity.origin + port * renderEntity.axis, renderEntity.axis );
			}
		}
		PlayMountSound( *this, "snd_soundTurbo", SND_CHANNEL_ITEM );
	}
	const bool	turbo	= now < turboTime;
	const float maximum = turbo ? turboSpeed : spawnArgs.GetFloat( "veh_speedMax" );
	if ( turbo ) {
		// Boost doubles acceleration and pins the throttle rather than setting speed.
		increment *= 2.0f;
		forward = 127;
	}
	const float minimum	  = spawnArgs.GetFloat( "veh_speedMin" );
	const float idle	  = spawnArgs.GetFloat( "veh_speedIdle" );
	const bool	damaged	  = spawnArgs.GetInt( "vehRemovedSurfaces" ) || spawnArgs.GetInt( "electrifyTime" ) >= now;
	const bool	suspended = jkx::FighterSuspendedJK3( spawnArgs.GetInt( "q3_spawnflags" ), occupied, speed, forward );
	if ( damaged ) {
		speed = int( speed + increment );
	} else if ( suspended ) {
		speed = 0.0f;
	} else if ( ( occupied || speed <= 0.0f ) &&
				jkx::FighterThrottleReadyJK3( ground.fraction, physicsObj.OnGround( ), speed, forward, up ) ) {
		// A pilot jumping out of a moving fighter leaves the throttle locked.
		speed = int( jkx::FighterThrottleJK3(
			speed, forward, up, increment, spawnArgs.GetFloat( "veh_decelIdle" ) * modifier,
			spawnArgs.GetFloat( "veh_accelIdle" ) * modifier, idle, minimum, spawnArgs.GetFloat( "veh_braking" ),
			spawnArgs.GetBool( "veh_throttleSticks" ), valid ) );
	}
	const float	 percent = spawnArgs.GetFloat( "veh_strafePerc" );
	const int	 right = occupied && percent && !damaged && ( !valid || speed > 200.0f ) ? seat.mInputCmd.rightmove : 0;
	const idVec3 lateral = -idAngles( 0, viewAngles.yaw, 0 ).ToMat3( )[ 1 ];
	const int	 oldTime = spawnArgs.GetInt( "fighterStrafe" );
	int			 time	 = oldTime;
	velocity += lateral * jkx::FighterStrafeJK3( time, right, velocity * lateral, percent * maximum * 5.0f, modifier );
	if ( oldTime != time ) {
		spawnArgs.SetInt( "fighterStrafe", time );
	}
	speed = int( idMath::ClampFloat( minimum, maximum, speed ) );
	if ( !inSpace && viewAngles.pitch * 0.1f > 10.0f ) {
		speed = int( jkx::FighterDecrementJK3( viewAngles.pitch * 0.1f, modifier * 10.0f, speed ) );
	}
	gravity = jkx::FighterDescentJK3( true, damaged, entityNumber, suspended, gravity, inSpace, valid, speed, idle, up,
									  velocity.z );
	if ( !occupied ) {
		gravity = worldGravity;
	}
}
