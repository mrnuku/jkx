// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// PM_GroundTraceMissed is NPC-only. A jump pad is safe in either title,
// whereas only Academy explicitly protects path and scripted jumps.
constexpr bool PredictFatalFall( int age, bool jumpPad, bool academy, bool pathJump, bool scriptJump, bool drained ) {
	return age > 2000 && !jumpPad && !( academy && ( pathJump || scriptJump || drained ) );
}

constexpr bool BottomlessFall( float verticalVelocity, float drop ) {
	return verticalVelocity < 0.0f && drop > 256.0f;
}

constexpr float CrashLandDamageNPC( float verticalVelocity, int waterLevel ) {
	// PM_CrashLandDelta reads the actor's current water level, despite
	// receiving a second sample taken at the predicted landing.
	if ( waterLevel >= 3 ) {
		return 0.0f;
	}
	float delta = ( verticalVelocity < 0.0f ? -verticalVelocity : verticalVelocity ) / 10.0f;
	if ( waterLevel == 2 ) {
		delta *= 0.25f;
	} else if ( waterLevel == 1 ) {
		delta *= 0.5f;
	}
	// PM_DamageForDelta takes an integer before halving the damage.
	return delta >= 30.0f ? int( delta ) * 0.5f : 0.0f;
}

constexpr bool FatalImpactNPC( float drop, float normalZ, float speed, float impactZ, int waterLevel, int health ) {
	// Never predict a death on an ordinary step. The Academy maxDmg
	// calculation for Howlers is unused: both games compare against health.
	if ( drop < 128.0f ) {
		return false;
	}
	const float damage = normalZ > 0.5f ? CrashLandDamageNPC( impactZ, waterLevel ) : 10.0f * speed * 0.01875f;
	return damage >= health;
}
}
