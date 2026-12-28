// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Raven checks the shooter's safety first. After five seconds out of sight,
// the impact must also land close to the last known enemy position.
constexpr bool CoverFireDistance( bool explosive, int sightAge, float muzzleSquared, float missSquared ) {
	const float minimum = explosive ? 256.0f : 128.0f;
	const float maximum = minimum * 2.0f;
	return muzzleSquared >= minimum * minimum && ( sightAge <= 5000 || missSquared <= maximum * maximum );
}

constexpr bool SuppressiveFire( bool explosive, int sightAge, float muzzleSquared, float missSquared ) {
	return sightAge < 10000 && CoverFireDistance( explosive, sightAge, muzzleSquared, missSquared );
}

} // namespace jkx
