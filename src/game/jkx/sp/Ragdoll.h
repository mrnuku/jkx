#pragma once

namespace jkx {

// Academy's Kill marks a self-kill to keep ICARUS alive during the
// callback. G_RagDoll still tests that humanoid like any other victim.
constexpr bool AuthoredDeathFigure( bool academyHumanoid, bool scripted, bool supported, bool remove ) {
	return supported && !remove && ( academyHumanoid || !scripted );
}

// G_RagDoll's -1 is permanent. A timed inhibition includes the deadline.
constexpr bool RagDollEligibleJK3( int broadsword, int noRagTime, int now, bool disrupted ) {
	return broadsword != 0 && noRagTime != -1 && noRagTime < now && !disrupted;
}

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
