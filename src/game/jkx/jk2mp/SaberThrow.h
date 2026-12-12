#pragma once

namespace jkx {
// Raven JK2MP PM_WeaponLightsaber, saberFirstThrown and saberBackToOwner.
// Command times are milliseconds. Speed is in world units per second.
inline bool SaberBlockFacing( int rank, float facing, bool thrown ) {
	if ( rank < 1 || rank > 3 ) {
		return false;
	}
	const float threshold = rank == 3 ? 0.05f : ( rank == 2 ? 0.6f : 0.9f );
	return facing > threshold - ( thrown ? 0.25f : 0.0f );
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
		steerTime  = now + 50;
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

	int SteeringSpeed( int now, bool attack ) {
		if ( !rank || now < steerTime ) {
			return 0;
		}
		if ( returning ) {
			const bool fast = attack && rank == 3;
			steerTime		= now + ( fast ? 50 : 200 );
			return fast ? 1200 : 700;
		}
		if ( rank < 2 ) {
			return 0;
		}
		steerTime = now + ( rank == 3 ? 100 : 400 );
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
