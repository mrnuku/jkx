#pragma once

#include "../../vehicle/Movement.h"
#include "../../vehicle/AnimalGait.h"

namespace jkx {
// At the exact turbo deadline the regular speed limit already applies, but
// the walk cap starts one command later. Campaign playerState stores integers.
constexpr int AnimalSpeedJK3SP( float speed, int forward, float increment, float decel, float idle, float minimum,
								float maximum, float turboSpeed, int now, int turboUntil, bool walking ) {
	float cap = now < turboUntil ? turboSpeed : maximum;
	if ( now > turboUntil && walking ) {
		cap *= 0.275f;
	}
	return int( VehicleSpeedJK3( int( speed ), forward, increment, decel, idle, minimum, cap ) );
}
} // namespace jkx
