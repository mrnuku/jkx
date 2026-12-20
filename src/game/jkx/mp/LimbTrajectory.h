#pragma once

#include "ObjectTrajectory.h"

namespace jkx {
constexpr int LIMB_THINK_MSEC = 100;

// CG_General smooths the Academy model part only, never its physics.
// A correction beyond this distance replaces the displayed origin.
constexpr float LimbBlendJK3MP( float distanceSquared, float timeScale ) {
	return distanceSquared > 18000.0f ? 1.0f : 0.5f * timeScale;
}

// G_MissileImpact checks force fields separately from EF_BOUNCE_HALF.
// Limbs have no splash, so a damageable field still returns the part.
constexpr bool LimbReboundsJK2MP( int remaining, bool damageable, bool forceField ) {
	return remaining > 0 && ( !damageable || forceField );
}

// Only the next LimbThink sees the switch away from TR_GRAVITY.
// Cap the remaining lifetime there, without extending an earlier expiry.
constexpr int LimbRestDeadlineJK2MP( int nextThink, int expire ) {
	return expire < nextThink + 5000 ? expire : nextThink + 5000;
}

// BG_EvaluateTrajectory and BG_EvaluateTrajectoryDelta use DEFAULT_GRAVITY
// even on maps that change g_gravity. G_RunObject checks the level separately.
constexpr float LimbSpeedJK2MP( float speedZ, float seconds ) {
	return speedZ - objectGravityMP * seconds;
}

// SnapVectorTowards truncates even negative coordinates before adding one.
constexpr float LimbSnapJK2MP( float contact, float base ) {
	return float( int( contact ) + int( base > contact ) );
}
} // namespace jkx
