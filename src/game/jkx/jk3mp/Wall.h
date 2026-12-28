// Copyright (C) 2026 JKX
#pragma once
#include "../mp/JumpMove.h"

namespace jkx {
// PM_CheckJump has no time-since-ground field in multiplayer. Raven
// probes the floor instead and reserves half a rebound's height.
constexpr bool RunUpJK3MP( int rank, int forward, bool straight, float floorDistance ) {
	return rank >= 2 && forward > 0 && straight && floorDistance <= 80.0f;
}

constexpr jumpMove_t ReboundJK3MP( int rank, int forward, int right, float height, float verticalSpeed ) {
	if ( rank < 3 || verticalSpeed <= -1200.0f || height >= 418.0f - 840.0f / 2.5f / 2.0f ) {
		return jumpMove_t::None;
	}
	// Strafe has priority over forward and back on the eight-unit grab probe.
	return right > 0	 ? jumpMove_t::ReboundRight
		   : right < 0	 ? jumpMove_t::ReboundLeft
		   : forward > 0 ? jumpMove_t::ReboundForward
		   : forward < 0 ? jumpMove_t::ReboundBack
						 : jumpMove_t::None;
}
} // namespace jkx
