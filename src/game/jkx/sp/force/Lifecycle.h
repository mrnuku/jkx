// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// WP_ForcePowerAvailable exempts Levitation. PM_CheckJump uses the remaining
// balance separately when extending a jump beyond the ordinary height.
constexpr bool ForceAvailableSP( int energy, int cost, bool levitation = false ) {
	return levitation || energy >= cost;
}

constexpr bool MountedForceSP( bool academy, bool mount, int hands ) {
	return academy && mount && hands <= 1;
}

constexpr bool RestrictForceHandsJK3( bool twoHanded, bool secondary, bool singleThrowable, int mask ) {
	// A staff using its first blade alone may release the other hand.
	return secondary || ( twoHanded && mask && !( singleThrowable && !( mask & 2 ) ) );
}

constexpr bool ForceRegenDueSP( int now, int deadline, bool usingPower, bool guided, bool academy, bool saberMove ) {
	return now > deadline && !usingPower && !guided && !( academy && saberMove );
}

constexpr int ForceDeactivateDelayJK3( bool speed, bool protect, bool absorb, bool rage, bool sight ) {
	return speed || protect || absorb || rage || sight ? 500 : 1500;
}

constexpr int LightningCooldownSP( int rank ) {
	return rank < 2 ? 3000 : 1000;
}

// WP_ForcePowerRun extends an existing burst while held. Release leaves
// the last half-second deadline in place. Rank one ends with its pose.
constexpr int LightningDeadlineSP( int rank, int now, bool held, int deadline ) {
	return rank > 1 && held ? now + 500 : deadline;
}

constexpr bool LightningReadySP( int rank, int now, int ready, int energy ) {
	return rank > 0 && now >= ready && energy >= 25;
}

constexpr bool RoshTwinInRangeJK3( float distanceSquared ) {
	return distanceSquared <= 512.0f * 512.0f;
}

} // namespace jkx
