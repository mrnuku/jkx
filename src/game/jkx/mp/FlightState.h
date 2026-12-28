// Copyright (C) 2026 JKX
#pragma once
#include "../jk2mp/SaberThrow.h"
#include "../../mp/match/MatchDeadline.h"

namespace jkx {
struct saberFlight_t : saberThrow_t {
	idVec3 position		  = vec3_origin;
	idVec3 velocity		  = vec3_origin;
	float  yaw			  = 0.0f;
	int	   turnTime		  = 0;
	idVec3 turnPosition	  = vec3_origin;
	idVec3 launchPosition = vec3_origin;
	int	   launchRank	  = 0;

	void ShiftFlightTime( int deltaMsec ) {
		if ( rank || turnTime ) {
			mpMatchShiftTimeOrigin( launchTime, deltaMsec );
		}
		mpMatchShiftOptionalDeadline( turnTime, deltaMsec );
		mpMatchShiftOptionalDeadline( steerTime, deltaMsec );
		mpMatchShiftOptionalDeadline( throwDelay, deltaMsec );
	}

	void BeginReturn( int now ) {
		Return( );
		velocity.Zero( );
		turnTime	 = now;
		turnPosition = position;
	}
};
} // namespace jkx
