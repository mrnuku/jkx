// Copyright (C) 2026 JKX
#pragma once

#include "MissileFlight.h"

namespace jkx {
inline bool FlechetteFlightMP( const idProjectile &shot ) {
	return gameLocal.isMultiplayer &&
		   FlechetteFlightMP( GameVariant( shot.GetGameTitle( ), true ), shot.spawnArgs.GetBool( "flechette_grenade" ),
							  shot.spawnArgs.GetBool( "flechette_pellet" ) );
}

// Grenades and alternate repeater shots have gravity from launch. A
// flechette pellet retains linear flight until a shrapnel impact.
inline bool AcceleratedMissileMP( const idProjectile &shot ) {
	return gameLocal.isMultiplayer && shot.GetGameTitle( ) != TITLE_UNSET &&
		   ( shot.spawnArgs.GetBool( "repeater_alt" ) || shot.spawnArgs.GetBool( "flechette_grenade" ) ||
			 ( shot.spawnArgs.GetBool( "flechette_pellet" ) && shot.GetPhysics( )->GetGravity( ).z < 0.0f ) );
}

inline idVec3 FlightVelocityMP( idVec3 velocity, int elapsed ) {
	velocity.z = MissileLiftMP( velocity.z, elapsed );
	return velocity;
}
} // namespace jkx
