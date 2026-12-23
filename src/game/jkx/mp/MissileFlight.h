#pragma once

#include "ObjectTrajectory.h"

namespace jkx {
// Use the existing stopped-projectile snapshot only for a live grenade.
// Synchronized particles already transmit their rest time and origin.
constexpr bool RestingGrenadeMP( bool grenade, bool syncPhysics, bool launched, bool atRest ) {
	return grenade && !syncPhysics && launched && atRest;
}

enum class grenadeCorrectionMP_t {
	None,
	Hold,
	Resume
};

constexpr grenadeCorrectionMP_t GrenadeCorrectionMP( bool grenade, bool syncPhysics, bool stopped, bool moving,
													 bool locallyStopped ) {
	if ( !grenade || syncPhysics ) {
		return grenadeCorrectionMP_t::None;
	}
	if ( stopped ) {
		return grenadeCorrectionMP_t::Hold;
	}
	return moving && locallyStopped ? grenadeCorrectionMP_t::Resume : grenadeCorrectionMP_t::None;
}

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
