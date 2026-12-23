#pragma once

#include "ObjectTrajectory.h"

namespace jkx {
// rvPhysics_Particle advances by the incoming velocity before applying
// gravity. At a fixed tic, N translations therefore use 0..N-1 impulses.
// The server supplies the end of the first tic, including any prestep.
constexpr float MissileFallMP( int elapsed, int tic ) {
	if ( elapsed <= tic || tic <= 0 ) {
		return 0.0f;
	}
	return -0.5f * objectGravityMP * ( elapsed / 1000.0f ) * ( ( elapsed - tic ) / 1000.0f );
}

constexpr float MissileLiftMP( float lift, int elapsed ) {
	return elapsed > 0 ? GravityDelta( lift, -objectGravityMP, elapsed / 1000.0f ) : lift;
}
}
