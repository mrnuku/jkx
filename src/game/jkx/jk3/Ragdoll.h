// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr bool RagDollImmediateJK3( int broadsword, bool airborne, float speed, bool held = false ) {
	return held || broadsword > 1 || ( airborne && speed > 400.0f );
}

// G_RagAnimForPositioning gives a nearly vertical pelvis a small dead zone.
// CG_RagAnimForPositioning switches at horizontal instead. Both sample -Z.
constexpr bool RagFaceUpJK3( float pelvisNegativeZ, bool arena ) {
	return pelvisNegativeZ > ( arena ? 0.0f : 0.1f );
}

constexpr const char *RagAnimForPositioningJK3( float pelvisNegativeZ, bool arena ) {
	return RagFaceUpJK3( pelvisNegativeZ, arena ) ? "BOTH_DEADFLOP2" : "BOTH_DEADFLOP1";
}

} // namespace jkx
