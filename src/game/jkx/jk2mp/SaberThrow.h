#pragma once

#include "../mp/SaberFlight.h"

namespace jkx {
// Raven JK2MP PM_WeaponLightsaber, saberFirstThrown and saberBackToOwner.
// Command times are milliseconds. Speed is in world units per second.
constexpr bool SaberBlockFacing( int rank, float facing, bool thrown, bool academy = false, int strength = 0,
								 bool posed = true ) {
	if ( rank < 1 || rank > 3 ) {
		return false;
	}
	const float threshold = rank == 3 ? ( academy && posed ? 0.3f : 0.05f ) : ( rank == 2 ? 0.6f : 0.9f );
	return facing > threshold - ( thrown || ( academy && strength ) ? 0.25f : 0.0f );
}

struct saberThrow_t {
	int	 launchTime = 0;
	int	 steerTime	= 0;
	int	 throwDelay = 0;
	int	 rank		= 0;
	bool returning	= false;

	bool Launch( int now, int level, int &power ) {
		if ( rank || level < 1 || level > 3 || power < 20 || now <= throwDelay ) {
			return false;
		}
		power -= 20;
		launchTime = now;
		// G_RunThink first runs saberFirstThrown at FRAMETIME (100 ms).
		steerTime  = now + 100;
		rank	   = level;
		returning  = false;
		return true;
	}

	bool ShouldReturn( int now, float distance, bool held ) const {
		return distance >= 700 * rank || now - launchTime > 6000 || ( !held && now - launchTime > 500 );
	}

	void Return( ) {
		returning = true;
		steerTime = 0;
	}

	constexpr int SteeringSpeed( int now, bool attack, bool academy = false, float distance = 0 ) {
		if ( !rank || now < steerTime ) {
			return 0;
		}
		if ( returning ) {
			if ( academy ) {
				steerTime = now + ( rank >= 3 ? 1 : 51 );
				return ReturnSpeedJK3MP( rank, distance );
			}
			const bool fast = attack && rank == 3;
			// Both retail callbacks require speed < level.time. Store
			// the first eligible millisecond for the inclusive check above.
			steerTime = now + ( fast ? 50 : 200 ) + 1;
			return fast ? 1200 : 700;
		}
		if ( rank < 2 ) {
			return 0;
		}
		steerTime = now + ( rank == 3 ? 100 : 400 ) + 1;
		return 500;
	}

	bool Catch( int now, float distance ) {
		if ( !returning || distance > 32 ) {
			return false;
		}
		rank	   = 0;
		returning  = false;
		throwDelay = now + 300;
		return true;
	}
};
}
