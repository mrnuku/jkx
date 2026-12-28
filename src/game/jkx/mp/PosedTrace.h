// Copyright (C) 2026 JKX
#pragma once

#include "../entity/WeaponShooterPolicy.h"

namespace jkx {

// CG_CalcMuzzlePoint keeps these sights on the view line rather than
// using the weapon's launch offset. Unlike a server shot it never snaps.
constexpr shooterMuzzle_t SightMuzzleJK3MP( weapon_t weapon ) {
	switch ( weapon ) {
		case weapon_t::WP_NONE:
		case weapon_t::WP_DISRUPTOR:
		case weapon_t::WP_STUN_BATON:
		case weapon_t::WP_MELEE:
		case weapon_t::WP_SABER:
			return { 0, 0, 0 };
		default:
			return WeaponShooterMuzzleMP( weapon );
	}
}

struct crosshairTrace_t {
	bool  posed;
	float range;
};

enum class reticleContact_t {
	Reject,
	Hull,
	ConfirmPose
};

constexpr reticleContact_t ReticleContactJK3MP( bool actor, bool stale, bool posed ) {
	if ( actor && stale ) {
		return reticleContact_t::Reject;
	}
	return actor && posed ? reticleContact_t::ConfirmPose : reticleContact_t::Hull;
}

constexpr crosshairTrace_t CrosshairTraceJK3MP( bool dynamic, bool precision, float distanceCull ) {
	return { dynamic && precision, dynamic ? distanceCull : 131072.0f };
}

} // namespace jkx
