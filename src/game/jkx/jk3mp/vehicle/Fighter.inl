#include "Fighter.h"
#include "Ground.h"

void jkxMount::ProcessFighterJK3MP( const rvVehiclePosition &seat, const trace_t &ground, bool inSpace,
									idVec3 &velocity, int &gravity ) {
	const bool occupied = seat.IsOccupied( );
	const int  now		= gameLocal.time;
	gravity				= jkx::FighterInitialGravityJK3MP( occupied, spawnArgs.GetInt( "veh_gravity" ), gravity );
	if ( spawnArgs.GetInt( "vehDropUntil" ) >= now ) {
		speed	= 0.0f;
		gravity = 800;
		return;
	}
	const float modifier  = MS2SEC( gameLocal.GetMSec( ) ) * 60.0f;
	const float increment = spawnArgs.GetFloat( "veh_acceleration" ) * modifier;
	const bool	valid	  = jkx::FighterGroundJK3( ground.fraction, ground.c.normal.z );
	const int	up		  = occupied ? seat.mInputCmd.upmove : 0;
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
	const float maximum		 = boosting ? turbo : spawnArgs.GetFloat( "veh_speedMax" );
	const float minimum		 = spawnArgs.GetFloat( "veh_speedMin" );
	const float idle		 = spawnArgs.GetFloat( "veh_speedIdle" );
	const bool	damaged		 = spawnArgs.GetInt( "vehRemovedSurfaces" ) != 0;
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
