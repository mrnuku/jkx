#pragma once

#include "../../movement/Gait.h"
#include "../../movement/Movement.h"
#include "../../sp/MovementSpeed.h"

namespace jkx {

constexpr bool DirectFocusJK3MP( bool enemy, bool leader, bool goal ) {
	// A follower's retry can target a temporary landing point. The
	// original guide must still own its active follow goal.
	return enemy || ( leader && goal );
}

constexpr bool MovingLegsJK3MP( bool direct, bool navigating, int forward, int right ) {
	return direct ? forward != 0 || right != 0 : navigating;
}

constexpr float NoclipAcceleration( bool academyArena ) {
	return academyArena ? AccelerationMP( false ) : groundAccelerate;
}

// codemp PM_CmdScale omits upmove, even though PM_NoclipMove
// adds that command to the final wish vector.
constexpr float NoclipSpeedJK3MP( float speed, float axis, float horizontal, float length ) {
	return horizontal > 0.0f ? speed * axis * length / ( 127.0f * horizontal ) : 0.0f;
}

enum class wampaGait_t {
	Keep,
	Far,
	Close,
	Walk
};

constexpr wampaGait_t WampaGaitJK3MP( bool visible, float distance, int runSpeed ) {
	if ( visible && distance > 384 && runSpeed == 180 ) {
		return wampaGait_t::Far;
	}
	if ( distance > 256 && runSpeed == 300 ) {
		return wampaGait_t::Close;
	}
	return distance < 128 ? wampaGait_t::Walk : wampaGait_t::Keep;
}

constexpr const char *ForwardClipJK3MP( bool rancor, bool wampa, bool running, int runSpeed ) {
	// Rancors have no run cycle. Wampas run upright until they go on all fours.
	return rancor || !running ? "BOTH_WALK1" : wampa && runSpeed != 300 ? "BOTH_RUN2" : "BOTH_RUN1";
}

// PM_Footsteps uses the sign of the local command even when an enemy
// chase still points forward. A pure sidestep uses the forward cycle.
constexpr bool BackwardGaitJK3MP( bool command, int forward, bool retreat, bool backward ) {
	return command ? forward < 0 : retreat || backward;
}

constexpr const char *HumanoidGaitJK3MP( bool running, bool backward, bool crouched, bool fixed, bool saber, bool melee,
										 int style, int holstered, bool speed ) {
	if ( crouched ) {
		return backward ? "BOTH_CROUCH1WALKBACK" : "BOTH_CROUCH1WALK";
	}
	// Partially holstered pairs use the single-blade cycle. Even a
	// fully ignited pair runs backwards with RUNBACK2 in codemp.
	const bool paired = style == 6 || style == 7;
	const bool lit	  = holstered < ( paired ? 2 : 1 ) && UseSaberGaitJK3MP( fixed, saber, melee, running, backward );
	return WeaponGait( gameVariant_t::JK3MP, lit, style, running, backward, true, speed, holstered == 0 );
}

} // namespace jkx
