#pragma once
#include "../jk2mp/Movement.h"

namespace jkx {
enum class forceHoldMP_t {
	Grip,
	Lightning,
	TwoHandedLightning
};

// Outcast uses its grip pose for both holds. Academy PM_Weapon checks Grip
// first, then reserves two-handed Lightning for unarmed rank-three casters.
constexpr forceHoldMP_t ForceHoldMP( bool academy, bool grip, bool melee, int lightningRank ) {
	if ( !academy || grip ) {
		return forceHoldMP_t::Grip;
	}
	return melee && lightningRank > 2 ? forceHoldMP_t::TwoHandedLightning : forceHoldMP_t::Lightning;
}

constexpr bool ChokeLegsMP( bool academy, bool grounded ) {
	return academy && !grounded;
}

// BG_InSpecialJump differs even for the common MP move set. A directional
// Force flip (BOTH_FLIP_B) is not the acrobatic backflip (BOTH_FLIP_BACK1).
constexpr bool SpecialJumpMP( jumpMove_t move, bool academy ) {
	return ( move >= jumpMove_t::Backflip && move <= jumpMove_t::DismountRight ) ||
		   ( academy && ( move == jumpMove_t::StopLeft || move == jumpMove_t::StopRight ) );
}

// Animation ownership only. Touchdown clears movement prediction immediately,
// but PM_ForceLegsAnim cannot replace a live special jump with a normal landing.
struct jumpPoseMP_t {
	jumpMove_t move		 = jumpMove_t::None;
	int		   start	 = 0;
	int		   until	 = 0;
	bool	   legsOnly	 = false;
	bool	   inAirAnim = false;
	bool	   landed	 = false;

	bool Active( int now ) const {
		return move != jumpMove_t::None && start <= now && now < until;
	}

	void Airborne( jumpMove_t request, int time, int duration, bool legs, bool clearBelow ) {
		if ( landed ) {
			inAirAnim = false;
		}
		landed	  = false;
		inAirAnim = inAirAnim || clearBelow;
		move	  = request;
		start	  = time;
		until	  = time + duration;
		legsOnly  = legs;
	}

	bool Land( int now, bool academy ) {
		if ( !Active( now ) || !SpecialJumpMP( move, academy ) ) {
			*this = jumpPoseMP_t( );
			return false;
		}
		// PM_CrashLand shortens only the run itself to TIMER_LAND. Do not
		// extend it every grounded frame or interrupt the dismount flip.
		if ( !landed && inAirAnim && ( move == jumpMove_t::WallRunLeft || move == jumpMove_t::WallRunRight ) ) {
			until = now + 130;
		}
		landed = true;
		return true;
	}
};

// PM_ContinueLegsAnim keeps the current clip. A fresh takeoff can reuse a
// finished clip before an intervening gait reaches a remote actor.
constexpr bool RestartJumpMP( int start, int previousStart, int previousEnd ) {
	return previousEnd >= 0 && start > previousStart && start >= previousEnd;
}
} // namespace jkx
