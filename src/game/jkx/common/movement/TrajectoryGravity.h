// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {
// BG_EvaluateTrajectory uses DEFAULT_GRAVITY for TR_GRAVITY in both
// arenas. Local gravity only controls the G_RunObject response.
constexpr float objectGravityMP = 800.0f;

// LaunchItem, alternate repeater shots and flechette grenades start in
// TR_GRAVITY. Flechette shrapnel switches only after the first reflection.
template<class Vector> inline Vector TrajectoryGravity( gameVariant_t variant, const Vector &nativeGravity ) {
	if ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) {
		return Vector{ 0.0f, 0.0f, -objectGravityMP };
	}
	return nativeGravity;
}
} // namespace jkx
