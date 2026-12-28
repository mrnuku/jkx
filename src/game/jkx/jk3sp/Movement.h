// Copyright (C) 2026 JKX
#pragma once
#include <string.h>
#include "../movement/Wall.h"
#include "../jk3/movement/Recovery.h"

// Academy SP PM_CheckJump, PM_SaberAttackForMovement and G_TryingCartwheel.
namespace jkx {
enum class knockdownInput_t {
	Free,
	TurnOnly,
	Locked
};

// PM_InKnockDown and PM_AdjustAnglesForKnockdown. A Force getup includes
// lateral rolls even at levitation rank zero. It restores turning, not attacks.
inline knockdownInput_t KnockdownInputJK3( const char *clip, int fall, int special, int remaining ) {
	if ( fall ) {
		if ( ( special == 2 && remaining >= 300 ) || ( special == 5 && remaining >= 550 ) ) {
			return knockdownInput_t::Free;
		}
		return knockdownInput_t::Locked;
	}
	if ( remaining <= 0 ) {
		return knockdownInput_t::Free;
	}
	if ( strstr( clip, "BOTH_FORCE_GETUP_" ) == clip || strstr( clip, "BOTH_GETUP_BROLL_" ) == clip ||
		 strstr( clip, "BOTH_GETUP_FROLL_" ) == clip ) {
		return knockdownInput_t::TurnOnly;
	}
	return strstr( clip, "BOTH_GETUP" ) == clip ? knockdownInput_t::Locked : knockdownInput_t::Free;
}

// PM_CheckRollGetup tests lateral intent first for eligibility, then
// gives the forward axis precedence even on a diagonal at rank zero.
constexpr const char *RollGetupJK3( int fall, int forward, int right, int levitation ) {
	if ( fall < 1 || fall > 5 || ( !right && ( !forward || levitation <= 0 ) ) ) {
		return nullptr;
	}
	const bool front = fall == 3 || fall == 5;
	if ( forward ) {
		return forward > 0 ? ( front ? "BOTH_GETUP_FROLL_F" : "BOTH_GETUP_BROLL_F" )
						   : ( front ? "BOTH_GETUP_FROLL_B" : "BOTH_GETUP_BROLL_B" );
	}
	return right > 0 ? ( front ? "BOTH_GETUP_FROLL_R" : "BOTH_GETUP_BROLL_R" )
					 : ( front ? "BOTH_GETUP_FROLL_L" : "BOTH_GETUP_BROLL_L" );
}

// PM_CheckJump rejects ground kicks, hilt strikes and the straight rolling
// recoveries even before deciding whether the player can use levitation.
inline bool GroundKickJK3( const char *clip ) {
	static const char *const kicks[] = { "BOTH_A7_KICK_F",	   "BOTH_A7_KICK_B",	 "BOTH_A7_KICK_R",
										 "BOTH_A7_KICK_L",	   "BOTH_A7_KICK_S",	 "BOTH_A7_KICK_BF",
										 "BOTH_A7_KICK_RL",	   "BOTH_A7_HILT",		 "BOTH_GETUP_BROLL_B",
										 "BOTH_GETUP_BROLL_F", "BOTH_GETUP_FROLL_B", "BOTH_GETUP_FROLL_F" };
	for ( const char *kick : kicks ) {
		if ( !strcmp( clip, kick ) ) {
			return true;
		}
	}
	return false;
}

// An airborne kick protects only the animation at the start of levitation.
// It does not prevent ascent, Force use or the initial Force jump sound.
inline bool HoldAirKickJK3( const char *clip, int remaining ) {
	return remaining > 0 && ( !strcmp( clip, "BOTH_A7_KICK_F_AIR" ) || !strcmp( clip, "BOTH_A7_KICK_B_AIR" ) ||
							  !strcmp( clip, "BOTH_A7_KICK_R_AIR" ) || !strcmp( clip, "BOTH_A7_KICK_L_AIR" ) );
}

// Academy additions to PM_InSpecialJump. Directional mid-ascent flips
// (BOTH_FLIP_B, etc.) deliberately leave held-jump control to the player.
inline bool SpecialJumpJK3( const char *clip ) {
	static const char *const jumps[] = { "BOTH_BUTTERFLY_FL1",
										 "BOTH_BUTTERFLY_FR1",
										 "BOTH_JUMPATTACK6",
										 "BOTH_JUMPATTACK7",
										 "BOTH_FORCELONGLEAP_START",
										 "BOTH_FORCELONGLEAP_ATTACK",
										 "BOTH_FORCEWALLRUNFLIP_START",
										 "BOTH_FORCEWALLRUNFLIP_END",
										 "BOTH_FORCEWALLRUNFLIP_ALT",
										 "BOTH_FLIP_ATTACK7",
										 "BOTH_FLIP_HOLD7",
										 "BOTH_FLIP_LAND",
										 "BOTH_A7_SOULCAL",
										 "BOTH_ALORA_FLIP_B",
										 "BOTH_FORCEWALLREBOUND_FORWARD",
										 "BOTH_FORCEWALLREBOUND_BACK",
										 "BOTH_FORCEWALLREBOUND_LEFT",
										 "BOTH_FORCEWALLREBOUND_RIGHT",
										 "BOTH_FORCEWALLHOLD_FORWARD",
										 "BOTH_FORCEWALLHOLD_BACK",
										 "BOTH_FORCEWALLHOLD_LEFT",
										 "BOTH_FORCEWALLHOLD_RIGHT",
										 "BOTH_FORCEWALLRELEASE_FORWARD",
										 "BOTH_FORCEWALLRELEASE_BACK",
										 "BOTH_FORCEWALLRELEASE_LEFT",
										 "BOTH_FORCEWALLRELEASE_RIGHT" };
	for ( const char *jump : jumps ) {
		if ( !strcmp( clip, jump ) ) {
			return true;
		}
	}
	return false;
}

inline bool ReboundPoseJK3( const char *clip, int remaining, bool commonSpecial ) {
	// The backflip exception lets a player rebound from the wall behind them.
	return remaining <= 100 || ( !commonSpecial && !SpecialJumpJK3( clip ) ) || !strcmp( clip, "BOTH_FLIP_BACK1" ) ||
		   !strcmp( clip, "BOTH_FLIP_BACK2" ) || !strcmp( clip, "BOTH_FLIP_BACK3" ) ||
		   !strcmp( clip, "BOTH_ALORA_FLIP_B" ) || !strcmp( clip, "BOTH_FORCEWALLREBOUND_FORWARD" ) ||
		   !strcmp( clip, "BOTH_FORCEWALLREBOUND_BACK" ) || !strcmp( clip, "BOTH_FORCEWALLREBOUND_LEFT" ) ||
		   !strcmp( clip, "BOTH_FORCEWALLREBOUND_RIGHT" );
}

constexpr bool CanReboundJK3( int rank, int power, int airTime, float ascent, float verticalSpeed,
							  bool debugMelee = false ) {
	// Kung fu removes only the height cap (forceJumpHeightMax[3] - G_ForceWallJumpStrength() / 2).
	return rank >= 3 && power > 10 && airTime > 250 && ( debugMelee || ascent < 250 ) && verticalSpeed > -1200;
}

inline bool CanLongLeapJK3( int rank, int power, int speedAge, int forward, int right ) {
	return rank >= 3 && power >= 20 && speedAge >= 0 && speedAge <= 250 && forward > 0 && right == 0;
}

inline bool TryingCartwheelJK3( int rank, int right, bool attack, bool grounded, int up, bool jumping, int airTime ) {
	// G_TryingCartwheel, default controls. OpenJK narrows the launch window to 50 ms.
	// Walking off an edge also updates lastOnGround, but never sets PMF_JUMPING.
	return rank > 0 && right && attack && ( grounded ? up > 0 : jumping && airTime >= 0 && airTime <= 50 );
}
}
