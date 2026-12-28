// Copyright (C) 2026 JKX
#pragma once
#include <string.h>
#include "JumpMove.h"
#include "../movement/Stride.h"

namespace jkx {
// Raven's PM_CheckJump, BG_FlippingAnim and BG_InSpecialJump use
// overlapping but different lists. Classify the actual legs, even when
// the saber controller (rather than StartJumpMove) requested the clip.
struct flipPoseMP_t {
	bool direct;
	bool flipping;
	bool special;
	bool allowRebound;
};

inline flipPoseMP_t FlipPoseMP( const char *legs, bool academy ) {
	if ( !strcmp( legs, "BOTH_FLIP_F" ) || !strcmp( legs, "BOTH_FLIP_B" ) || !strcmp( legs, "BOTH_FLIP_L" ) ||
		 !strcmp( legs, "BOTH_FLIP_R" ) ) {
		return { true, true, false, true };
	}
	if ( !strcmp( legs, "BOTH_FLIP_BACK1" ) || !strcmp( legs, "BOTH_FLIP_BACK2" ) ||
		 !strcmp( legs, "BOTH_FLIP_BACK3" ) ) {
		// Academy lets a backflip chain into a kick off the wall behind us.
		return { false, true, true, true };
	}
	// The wall runs themselves are deliberately classified as flips.
	static const char *const common[] = { "BOTH_WALL_RUN_RIGHT",	 "BOTH_WALL_RUN_LEFT",	 "BOTH_WALL_RUN_RIGHT_FLIP",
										  "BOTH_WALL_RUN_LEFT_FLIP", "BOTH_WALL_FLIP_RIGHT", "BOTH_WALL_FLIP_LEFT",
										  "BOTH_WALL_FLIP_BACK1",	 "BOTH_BUTTERFLY_LEFT",	 "BOTH_BUTTERFLY_RIGHT" };
	for ( const char *clip : common ) {
		if ( !strcmp( legs, clip ) ) {
			return { false, true, true, false };
		}
	}
	static const char *const flips[] = {
		"BOTH_WALL_RUN_RIGHT_STOP", "BOTH_WALL_RUN_LEFT_STOP", "BOTH_ARIAL_LEFT",
		"BOTH_ARIAL_RIGHT",			"BOTH_ARIAL_F1",		   "BOTH_CARTWHEEL_LEFT",
		"BOTH_CARTWHEEL_RIGHT",		"BOTH_JUMPFLIPSLASHDOWN1", "BOTH_JUMPFLIPSTABDOWN" };
	for ( const char *clip : flips ) {
		if ( !strcmp( legs, clip ) ) {
			return { false, true, academy, !academy };
		}
	}
	if ( academy ) {
		static const char *const extra[] = {
			"BOTH_BUTTERFLY_FL1",		 "BOTH_BUTTERFLY_FR1",		  "BOTH_JUMPATTACK6",  "BOTH_JUMPATTACK7",
			"BOTH_FORCEWALLRUNFLIP_END", "BOTH_FORCEWALLRUNFLIP_ALT", "BOTH_FLIP_ATTACK7", "BOTH_A7_SOULCAL" };
		for ( const char *clip : extra ) {
			if ( !strcmp( legs, clip ) ) {
				return { false, true, true, false };
			}
		}
		static const char *const specials[] = { "BOTH_FJSS_TR_BL",
												"BOTH_FJSS_TL_BR",
												"BOTH_FORCELEAP2_T__B_",
												"BOTH_FORCELONGLEAP_START",
												"BOTH_FORCELONGLEAP_ATTACK",
												"BOTH_FORCEWALLRUNFLIP_START",
												"BOTH_FLIP_HOLD7",
												"BOTH_FLIP_LAND",
												"BOTH_FORCEWALLHOLD_FORWARD",
												"BOTH_FORCEWALLHOLD_BACK",
												"BOTH_FORCEWALLHOLD_LEFT",
												"BOTH_FORCEWALLHOLD_RIGHT",
												"BOTH_FORCEWALLRELEASE_FORWARD",
												"BOTH_FORCEWALLRELEASE_BACK",
												"BOTH_FORCEWALLRELEASE_LEFT",
												"BOTH_FORCEWALLRELEASE_RIGHT" };
		for ( const char *clip : specials ) {
			if ( !strcmp( legs, clip ) ) {
				return { false, false, true, false };
			}
		}
		if ( !strcmp( legs, "BOTH_FORCEWALLREBOUND_FORWARD" ) || !strcmp( legs, "BOTH_FORCEWALLREBOUND_BACK" ) ||
			 !strcmp( legs, "BOTH_FORCEWALLREBOUND_LEFT" ) || !strcmp( legs, "BOTH_FORCEWALLREBOUND_RIGHT" ) ) {
			return { false, false, true, true };
		}
	}
	return { false, false, false, true };
}

inline int BodyBlendMP( const char *from, const char *to, bool academy, bool server, bool enabled ) {
	// Raven blends the server's bolt pose independently of cg_animBlend.
	// A listen server shares that authoritative animator with its local view.
	if ( server ) {
		return 150;
	}
	if ( !enabled ) {
		return 0;
	}
	// CG_SetLerpFrameAnimation lengthens both sides of a flip, including
	// the exit to an ordinary stance. Check each channel's previous clip.
	if ( FlipPoseMP( to, academy ).flipping || FlipPoseMP( from, academy ).flipping ) {
		return 200;
	}
	return academy ? 100 : 150;
}

inline bool JumpingAnimJK3MP( const char *legs ) {
	static const char *const jumping[] = {
		"BOTH_JUMP1",			"BOTH_INAIR1",			"BOTH_LAND1",			"BOTH_LAND2",
		"BOTH_JUMPBACK1",		"BOTH_INAIRBACK1",		"BOTH_LANDBACK1",		"BOTH_JUMPLEFT1",
		"BOTH_INAIRLEFT1",		"BOTH_LANDLEFT1",		"BOTH_JUMPRIGHT1",		"BOTH_INAIRRIGHT1",
		"BOTH_LANDRIGHT1",		"BOTH_FORCEJUMP1",		"BOTH_FORCEINAIR1",		"BOTH_FORCELAND1",
		"BOTH_FORCEJUMPBACK1",	"BOTH_FORCEINAIRBACK1", "BOTH_FORCELANDBACK1",	"BOTH_FORCEJUMPLEFT1",
		"BOTH_FORCEINAIRLEFT1", "BOTH_FORCELANDLEFT1",	"BOTH_FORCEJUMPRIGHT1", "BOTH_FORCEINAIRRIGHT1",
		"BOTH_FORCELANDRIGHT1" };
	for ( const char *clip : jumping ) {
		if ( !strcmp( legs, clip ) ) {
			return true;
		}
	}
	return false;
}

// PM_SetSaberMove leaves an ordinary stationary cut on the torso
// until the current jump, landing or acrobatic legs clip is clear.
inline bool StationarySaberLegsJK3MP( const char *legs ) {
	const flipPoseMP_t pose = FlipPoseMP( legs, true );
	if ( pose.flipping || pose.special ) {
		return false;
	}
	return !JumpingAnimJK3MP( legs );
}

// CG_G2PlayerAngles and BG_G2PlayerAngles fold the velocity angle
// around 90 degrees. Only backward diagonals reverse the result.
constexpr float MovementYawMP( float movementYaw, int direction ) {
	float angle = movementYaw < 0.0f ? -movementYaw : movementYaw;
	if ( angle > 90.0f ) {
		angle = 180.0f - angle;
	}
	if ( angle > 60.0f ) {
		angle = 60.0f;
	}
	return ( movementYaw < 0.0f ) != ( direction == 3 || direction == 5 ) ? -angle : angle;
}

// CG_SwingAngles uses a 40 degree tolerance in Outcast. Academy's
// BG_SwingAngles passes zero, so it always uses the fast branch.
constexpr float LegSwingStepMP( float distance, int frameTime, bool academy ) {
	const float tolerance = academy ? 0.0f : 40.0f;
	const float scale	  = distance < tolerance * 0.5f ? 0.5f : distance < tolerance ? 1.0f : 2.0f;
	return frameTime * scale * ( academy ? 0.65f : 0.3f );
}

constexpr float MovementTorsoYawJK2MP( int direction ) {
	const int offsets[] = { 0, 22, 45, -22, 0, 22, -45, -22 };
	return direction >= 0 && direction < 8 ? offsets[ direction ] * 0.25f : 0.0f;
}

// Q4 forwards usercmds, not Raven's angles2[YAW]. Keep one direction
// per backed-up command so a neutral replay never inherits a later turn.
struct movementDirHistory_t {
	static constexpr int capacity = 256; // MAX_USERCMD_BACKUP

	struct sample_t {
		int frame	  = -1;
		int direction = 0;
	};

	sample_t samples[ capacity ]{ };

	constexpr void Record( int frame, int direction ) {
		samples[ frame & ( capacity - 1 ) ] = { frame, direction };
	}

	constexpr int Restore( int frame ) const {
		const sample_t &sample = samples[ frame & ( capacity - 1 ) ];
		return sample.frame == frame ? sample.direction : 0;
	}
};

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

// PM_CrashLand runs before PM_Footsteps. A hard fall or a bounce pad
// still resets the cadence, even though neither requests a boot sample.
constexpr bool LandingStepMP( int &cycle, float delta, bool crouch, bool feet, bool waist, bool noDamage ) {
	if ( crouch ) {
		delta *= 2.0f;
	}
	if ( waist ) {
		delta *= 0.25f;
	} else if ( feet ) {
		delta *= 0.5f;
	}
	if ( delta < 1.0f ) {
		return false;
	}
	cycle = 0;
	return !noDamage && delta <= 7.0f;
}

// Both MP versions pause PM_Footsteps in air and while coasting.
// Animation frames own dry contacts. A bob crossing only requests
// EV_FOOTSPLASH or EV_SWIM, which use the same bank within each title.
constexpr bool SplashMP( int &cycle, int msec, bool ground, bool moving, float speed, bool crouch, bool run,
						 bool feetOrWaist, bool *bobCrossed = nullptr ) {
	if ( bobCrossed ) {
		*bobCrossed = false;
	}
	if ( !ground ) {
		return false;
	}
	if ( !moving ) {
		if ( speed < 5.0f ) {
			cycle = 0;
		}
		return false;
	}
	const bool crossed = AdvanceStride( cycle, GroundStride( crouch, run, false ), msec );
	if ( bobCrossed ) {
		*bobCrossed = crossed;
	}
	return feetOrWaist && crossed;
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
		   ( academy && ( move == jumpMove_t::StopLeft || move == jumpMove_t::StopRight ||
						  InVerticalWallMoveMP( move ) || AerialMP( move ) ) );
}

// Outcast PM_Weapon writes WP_SABER into both the command and current slot.
// PM_InRollComplete still applies after the legs timer hits zero.
constexpr bool KeepSaberJK2MP( jumpMove_t move, bool lastRoll ) {
	return InRollMP( move ) || SpecialJumpMP( move, false ) || lastRoll;
}

// PM_CrashLand restores the weapon stance before PM_Weapon can start
// another attack. Don't restart the interrupted pose after the legs recover.
struct weaponLandingMP_t {
	int time = -1;

	constexpr bool Interrupts( int shotTime ) const {
		return time >= 0 && shotTime < time;
	}

	constexpr bool Ready( int now, int landingStart ) const {
		return time >= 0 && ( now == time || landingStart == time );
	}
};

enum class landingMP_t {
	None,
	Forward,
	Backward,
	Left,
	Right,
	KickForward,
	KickBack,
	KickRight,
	KickLeft
};

constexpr landingMP_t KickLandingJK3MP( int direction ) {
	return direction == 0	? landingMP_t::KickForward
		   : direction == 1 ? landingMP_t::KickBack
		   : direction == 2 ? landingMP_t::KickRight
		   : direction == 3 ? landingMP_t::KickLeft
							: landingMP_t::None;
}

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
		case landingMP_t::KickForward:
			return "BOTH_FORCELAND1";
		case landingMP_t::KickBack:
			return "BOTH_FORCELANDBACK1";
		case landingMP_t::KickRight:
			return "BOTH_FORCELANDRIGHT1";
		case landingMP_t::KickLeft:
			return "BOTH_FORCELANDLEFT1";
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

// Outcast PM_SetAnimFinal samples FP_SPEED when accepting the pose. A
// replacement cast can have started already by the next snapshot. Match
// this admission only, never infer it from the latest Force deadlines.
struct speedJumpJK2MP_t {
	int		   life	 = 0;
	int		   start = 0;
	jumpMove_t move	 = jumpMove_t::None;

	constexpr bool Matches( int actorLife, int time, jumpMove_t request ) const {
		return request != jumpMove_t::None && life == actorLife && start == time && move == request;
	}

	constexpr bool Admit( speedJumpJK2MP_t &previous, int currentLife, int actorLife, int time, jumpMove_t request ) {
		// Initial-state replay can repeat the last reliable admission. Keep
		// the preceding jump until its last snapshot has passed.
		if ( actorLife < currentLife || actorLife < life || ( actorLife == life && time < start ) ||
			 Matches( actorLife, time, request ) ) {
			return false;
		}
		previous = *this;
		*this	 = { actorLife, time, request };
		return true;
	}
};

constexpr int JumpLegHoldMP( int duration, bool speedAdmission ) {
	return speedAdmission ? static_cast<int>( duration / 1.7 ) : duration;
}

// Both versions of PM_CheckJump use the FORCELAND clips, despite
// still climbing. PM_CrashLand chooses a separate pose at touchdown.
constexpr const char *AirLandClipMP( jumpMove_t move ) {
	switch ( move ) {
		case jumpMove_t::ForceForward:
			return "BOTH_FORCELAND1";
		case jumpMove_t::ForceBack:
			return "BOTH_FORCELANDBACK1";
		case jumpMove_t::ForceLeft:
			return "BOTH_FORCELANDLEFT1";
		case jumpMove_t::ForceRight:
			return "BOTH_FORCELANDRIGHT1";
		default:
			return nullptr;
	}
}

constexpr bool ExtendingJumpMP( int rank, float height, float speed, bool held, int power ) {
	return rank >= 1 && rank <= 3 && height > forceJumpHeights[ 0 ] && height < forceJumpHeights[ rank ] && speed > 0 &&
		   held && power > 0;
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
	int			airLandStart = 0;

	bool Active( int now ) const {
		return move != jumpMove_t::None && start <= now && now < until;
	}

	void Airborne( jumpMove_t request, int time, int duration, bool legs, bool clearBelow, bool back = false ) {
		if ( !airborne ) {
			backwards = back;
			inAirAnim = false;
		}
		if ( airLandStart && airborne && move == request && start == time ) {
			inAirAnim = inAirAnim || clearBelow;
			return;
		}
		airLandStart = 0;
		airborne  = true;
		landing	  = landingMP_t::None;
		landed	  = false;
		inAirAnim = inAirAnim || clearBelow;
		move	  = request;
		start	  = time;
		until	  = time + duration;
		legsOnly  = legs;
	}

	bool BeginAirLand( int now, int duration, bool extending, bool ownsLegs, bool weaponBusy ) {
		if ( !airborne || airLandStart || !AirLandClipMP( move ) || until <= start || now < until || !extending ||
			 !ownsLegs || duration <= 0 ) {
			return false;
		}
		// Keep the request and its original stamp for snapshot identity. The
		// second pose owns a new hold and samples weaponTime again.
		airLandStart = now;
		until		 = now + duration;
		legsOnly	 = weaponBusy;
		return true;
	}

	bool BeginLanding( int now, landingMP_t request, int duration, bool both, bool saberSpecial ) {
		if ( !airborne || request == landingMP_t::None || duration <= 0 ) {
			return false;
		}
		// PM_CrashLand writes TIMER_LAND after the initial Force hold only
		// if the descent passed the clearance test and no special owns it.
		airLandStart = 0;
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
