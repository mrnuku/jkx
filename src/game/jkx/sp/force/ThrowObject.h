// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

enum class missileThrowSP_t {
	Ignore,
	Toss,
	Reflect,
	Accelerate
};

// Outcast accepts ordinary bolts too. Academy limits the field to
// weapons with mass. Both games let a player move their own thermals.
constexpr bool ThrowableMissileSP( bool academy, bool massive, bool owned, bool thermal, bool moving ) {
	return thermal || ( !owned && moving && ( !academy || massive ) );
}

constexpr bool MissileConeSP( float cone, float distance, float range, float facing ) {
	return cone >= 1.0f ? distance < 192.0f && facing >= 0.75f : distance < range && facing >= cone - 0.3f;
}

constexpr missileThrowSP_t MissileThrowSP( bool pull, bool restingThermal, float approach ) {
	if ( restingThermal ) {
		return missileThrowSP_t::Toss;
	}
	if ( pull ) {
		return missileThrowSP_t::Ignore;
	}
	return approach >= 0.0f ? missileThrowSP_t::Reflect : missileThrowSP_t::Accelerate;
}

constexpr float ThrowStrengthSP( bool pull, bool key, float distance ) {
	if ( pull ) {
		const float limit = key ? 100.0f : 200.0f;
		return distance < limit ? distance : limit;
	}
	return distance < 100.0f ? 200.0f - distance : 100.0f;
}

// Academy uses the Push rank even on a Pull. The target must lie between
// the caster and the object when pulling, beyond it when pushing.
constexpr bool AimObjectJK3( int pushRank, bool pull, float objectFacing, float enemyFacing, float facingFromEnemy ) {
	return pushRank > 2 && objectFacing > 0.25f && enemyFacing > 0.75f &&
		   ( pull ? facingFromEnemy <= -0.25f : facingFromEnemy > 0.25f );
}

constexpr bool ThrownChargeStopsSP( float normalZ, float speedZ ) {
	return normalZ > 0.7f && speedZ < 40.0f;
}

constexpr int ThrownChargeFuseSP( int draw ) {
	return 500 + draw;
}

} // namespace jkx
