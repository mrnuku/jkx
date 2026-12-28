// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Raven PlayerPain tests the means of death separately from the player's weapon.
constexpr bool PlayerPainPose( bool academy, bool thirdPerson, bool meleeWeapon, bool meleeHit, bool saberHit,
							   bool crush, int damage, int roll ) {
	return damage != -1 && ( meleeHit || damage == 0 || roll <= damage ) &&
		   ( ( ( meleeHit || saberHit ) && damage > 0 ) || crush ) && ( meleeWeapon || ( academy && thirdPerson ) );
}

constexpr bool PlayerPainLock( bool academy, bool both, int damage, bool repeated ) {
	// Both releases admit a repeat during torso-only pain. OpenJK Outcast
	// groups that exception under the full-body check, as does JKX Outcast.
	return ( both && damage > 30 ) || ( ( academy || both ) && repeated && damage > 10 );
}

constexpr int PlayerPainTier( int health ) {
	return health < 25 ? 0 : health < 50 ? 1 : health < 75 ? 2 : 3;
}

} // namespace jkx
