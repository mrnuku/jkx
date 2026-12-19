#pragma once
#include <string.h>
#include "../movement/Wall.h"

// Academy SP PM_CheckJump, PM_SaberAttackForMovement and G_TryingCartwheel.
namespace jkx {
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

struct rollCommandJK3_t {
	int	 forward;
	int	 right;
	bool active;
};

// PM_CmdForRoll reads the torso timer for longitudinal motion and the
// legs for sideways rolls. PM_AnimLength includes the last frame.
inline rollCommandJK3_t CmdForRollJK3( const char *clip, int legs, int torso, int length ) {
	if ( legs <= 0 ) {
		return { };
	}
	if ( !strcmp( clip, "BOTH_LK_DL_ST_T_SB_1_L" ) ) {
		return { legs < 3050 && legs > 550 ? -64 : 0, 0, true };
	}
	const bool front = !strcmp( clip, "BOTH_GETUP_FROLL_F" ) || !strcmp( clip, "BOTH_GETUP_FROLL_B" ) ||
					   !strcmp( clip, "BOTH_GETUP_FROLL_L" ) || !strcmp( clip, "BOTH_GETUP_FROLL_R" );
	if ( !front && strcmp( clip, "BOTH_GETUP_BROLL_F" ) && strcmp( clip, "BOTH_GETUP_BROLL_B" ) &&
		 strcmp( clip, "BOTH_GETUP_BROLL_L" ) && strcmp( clip, "BOTH_GETUP_BROLL_R" ) ) {
		return { };
	}
	const int elapsed = length - torso;
	switch ( clip[ 17 ] ) {
		case 'L':
		case 'R':
			return { 0, front && legs <= 250 ? 0 : clip[ 17 ] == 'R' ? 48 : -48, true };
		case 'B':
			return { torso > ( front ? 100 : 250 ) && elapsed >= ( front ? 200 : 350 ) ? -64 : 0, 0, true };
		case 'F':
			return { ( front ? torso > 100 : torso > 550 && elapsed >= 150 ) ? 64 : 0, 0, true };
		default:
			return { };
	}
}

// Academy PM_Footsteps selects RUNBACK2 even with the staff.
inline const char *SaberGaitJK3( int style, bool running, bool backward ) {
	if ( running ) {
		if ( backward ) {
			return "BOTH_RUNBACK2";
		}
		return style == 6 ? "BOTH_RUN_DUAL" : style == 7 ? "BOTH_RUN_STAFF" : "BOTH_RUN2";
	}
	if ( backward ) {
		return style == 6 ? "BOTH_WALKBACK_DUAL" : style == 7 ? "BOTH_WALKBACK_STAFF" : "BOTH_WALKBACK2";
	}
	return style == 6 ? "BOTH_WALK_DUAL" : style == 7 ? "BOTH_WALK_STAFF" : "BOTH_WALK2";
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

inline bool CanReboundJK3( int rank, int power, int airTime, float ascent, float verticalSpeed ) {
	// forceJumpHeightMax[3] - G_ForceWallJumpStrength() / 2
	return rank >= 3 && power > 10 && airTime > 250 && ascent < 250 && verticalSpeed > -1200;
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
