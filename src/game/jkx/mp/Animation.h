#pragma once
#include "../jk2mp/Movement.h"

namespace jkx {
// CG_PlayerAnimEvents only recovers a crossed key within three samples of
// either observed frame. On loop wrap it checks the tail of the old cycle.
// CG_RunLerpFrame instead checks each forward crossing without that limit.
// Frame numbers here are zero-based. The current frame had native dispatch.
constexpr bool CrossedStepMP( bool academy, int previous, int current, int key ) {
	if ( key <= previous || key == current ) {
		return false;
	}
	if ( current < previous ) {
		return academy && previous - current > 1 && key - previous <= 3;
	}
	return key < current && ( !academy || key - previous <= 3 || current - key <= 3 );
}

constexpr bool MissedLoopStepJK2MP( int previous, int current ) {
	return previous > current && current > 1;
}

// Outcast PM_Footsteps pauses the cycle in air and when coasting. Dry
// contacts come from CG_RunLerpFrame, never from a second step at the
// crossing. EV_FOOTSPLASH and EV_SWIM select the same splash bank.
constexpr bool SplashJK2MP( int &cycle, int msec, bool ground, bool moving, float speed, bool crouch, bool run,
							bool feetOrWaist ) {
	if ( !ground ) {
		return false;
	}
	if ( !moving ) {
		if ( speed < 5.0f ) {
			cycle = 0;
		}
		return false;
	}
	const float bobmove = crouch ? 0.5f : run ? 0.4f : 0.2f;
	const int	old		= cycle;
	cycle				= static_cast<int>( old + bobmove * msec ) & 255;
	return feetOrWaist && ( ( ( old + 64 ) ^ ( cycle + 64 ) ) & 128 ) != 0;
}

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

enum class landingMP_t {
	None,
	Forward,
	Backward,
	Left,
	Right
};

// Academy PM_CrashLand checks the current Force-jump legs before the
// ordinary inAirAnim gate. Outcast uses the takeoff direction instead.
constexpr landingMP_t LandingMP( bool academy, jumpMove_t legs, bool inAirAnim, bool backwards, bool saberSpecial ) {
	if ( academy && legs >= jumpMove_t::ForceForward && legs <= jumpMove_t::ForceLeft ) {
		return legs == jumpMove_t::ForceLeft	? landingMP_t::Left
			   : legs == jumpMove_t::ForceRight ? landingMP_t::Right
			   : legs == jumpMove_t::ForceBack	? landingMP_t::Backward
												: landingMP_t::Forward;
	}
	return !inAirAnim || saberSpecial ? landingMP_t::None : backwards ? landingMP_t::Backward : landingMP_t::Forward;
}

inline const char *LandingClipMP( landingMP_t landing ) {
	switch ( landing ) {
		case landingMP_t::Forward:
			return "BOTH_LAND1";
		case landingMP_t::Backward:
			return "BOTH_LANDBACK1";
		case landingMP_t::Left:
			return "BOTH_LANDLEFT1";
		case landingMP_t::Right:
			return "BOTH_LANDRIGHT1";
		default:
			return nullptr;
	}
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
	bool		airborne  = false;
	bool		backwards = false;
	landingMP_t landing	  = landingMP_t::None;

	bool Active( int now ) const {
		return move != jumpMove_t::None && start <= now && now < until;
	}

	void Airborne( jumpMove_t request, int time, int duration, bool legs, bool clearBelow, bool back = false ) {
		if ( !airborne ) {
			backwards = back;
			inAirAnim = false;
		}
		airborne  = true;
		landing	  = landingMP_t::None;
		landed	  = false;
		inAirAnim = inAirAnim || clearBelow;
		move	  = request;
		start	  = time;
		until	  = time + duration;
		legsOnly  = legs;
	}

	bool BeginLanding( int now, landingMP_t request, int duration, bool both, bool saberSpecial ) {
		if ( !airborne || request == landingMP_t::None || duration <= 0 ) {
			return false;
		}
		// PM_CrashLand writes TIMER_LAND after the initial Force hold only
		// if the descent passed the clearance test and no special owns it.
		landing	 = request;
		move	 = jumpMove_t::None;
		airborne = false;
		landed	 = true;
		legsOnly = !both;
		start	 = now;
		until	 = now + ( inAirAnim && !saberSpecial ? 130 : duration );
		return true;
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
		airborne = false;
		landed = true;
		return true;
	}
};

// A fresh takeoff can reuse a finished clip before an intervening gait
// reaches a remote actor. Outcast PM_SetAnim also forces RESTART for
// special jumps. Academy BG_SetAnim deliberately dropped that exception.
constexpr bool RestartJumpMP( int start, int previousStart, int previousEnd, jumpMove_t move, bool academy ) {
	return start > previousStart &&
		   ( ( previousEnd >= 0 && start >= previousEnd ) || ( !academy && SpecialJumpMP( move, false ) ) );
}

// PM_AdjustAngleForWallRun always requests both channels on losing the
// wall. The intentional jump off it respects weaponTime like PM_CheckJump.
constexpr bool JumpLegsOnlyMP( jumpMove_t move, bool weaponBusy, bool handBusy ) {
	return move != jumpMove_t::StopLeft && move != jumpMove_t::StopRight && ( weaponBusy || handBusy );
}
} // namespace jkx
