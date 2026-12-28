// Copyright (C) 2026 JKX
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

enum class deathHandoffSP_t {
	Wait,
	Hold,
	Start
};

// G_RagDoll does not promote an unobstructed body merely because its
// legs timer expired. Finish the AI death state even when retaining a pose.
constexpr deathHandoffSP_t DeathHandoffSP( bool playing, bool eligible, bool academyHumanoid, bool admitted ) {
	if ( eligible && ( academyHumanoid ? admitted : !playing ) ) {
		return deathHandoffSP_t::Start;
	}
	return playing ? deathHandoffSP_t::Wait : deathHandoffSP_t::Hold;
}

// The immediate-mode push precedes the ground test. Raven clears the
// solver input on ground even when that push changed the actor velocity.
constexpr float RagDollVelocityJK3SP( bool airborne, float velocity, bool vertical, int broadsword ) {
	return airborne ? ( velocity + ( vertical && broadsword > 1 ? 32.0f : 0.0f ) ) * 0.4f : 0.0f;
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
