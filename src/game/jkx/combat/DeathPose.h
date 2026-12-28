// Copyright (C) 2026 JKX
#pragma once

#include "HitRegion.h"

namespace jkx {
// Preserve the numbered death IDs previously used by both multiplayer titles.
enum deathClip_t {
	DEATH_BACKWARD1 = 26,
	DEATH_BACKWARD2,
	DEATH_FORWARD3,
	DEATH_CLIFF,
	DEATH_INAIR,
	DEATH_LAND,
	DEATH_CROUCHED,
	DEATH_ROLL,
	DEATH_FLIP,
	DEATH_SPIN_R,
	DEATH_SPIN_L,
	DEATH_SPIN_BACK,
	DEATH_LYING_UP,
	DEATH_LYING_DN,
	DEATH_FALLING_UP,
	DEATH_FALLING_DN
};

constexpr int lastDeathPose = DEATH_FALLING_DN;

inline const char *DeathPoseName( int pose ) {
	static const char *const names[] = { NULL,
										 "BOTH_DEATH1",
										 "BOTH_DEATH2",
										 "BOTH_DEATH3",
										 "BOTH_DEATH4",
										 "BOTH_DEATH5",
										 "BOTH_DEATH6",
										 "BOTH_DEATH7",
										 "BOTH_DEATH8",
										 "BOTH_DEATH9",
										 "BOTH_DEATH10",
										 "BOTH_DEATH11",
										 "BOTH_DEATH12",
										 "BOTH_DEATH13",
										 "BOTH_DEATH14",
										 "BOTH_DEATH15",
										 "BOTH_DEATH16",
										 "BOTH_DEATH17",
										 "BOTH_DEATH18",
										 "BOTH_DEATH19",
										 "BOTH_DEATH20",
										 "BOTH_DEATH21",
										 "BOTH_DEATH22",
										 "BOTH_DEATH23",
										 "BOTH_DEATH24",
										 "BOTH_DEATH25",
										 "BOTH_DEATHBACKWARD1",
										 "BOTH_DEATHBACKWARD2",
										 "BOTH_DEATHFORWARD3",
										 "BOTH_FALLDEATH1",
										 "BOTH_FALLDEATH1INAIR",
										 "BOTH_FALLDEATH1LAND",
										 "BOTH_DEATH_CROUCHED",
										 "BOTH_DEATH_ROLL",
										 "BOTH_DEATH_FLIP",
										 "BOTH_DEATH_SPIN_90_R",
										 "BOTH_DEATH_SPIN_90_L",
										 "BOTH_DEATH_SPIN_180",
										 "BOTH_DEATH_LYING_UP",
										 "BOTH_DEATH_LYING_DN",
										 "BOTH_DEATH_FALLING_UP",
										 "BOTH_DEATH_FALLING_DN" };
	static_assert( sizeof( names ) / sizeof( names[ 0 ] ) == lastDeathPose + 1 );
	return pose > 0 && pose <= lastDeathPose ? names[ pose ] : NULL;
}

inline int DeathPoseId( const char *clip ) {
	for ( int i = 1; clip && i <= lastDeathPose; ++i ) {
		if ( !strcmp( clip, DeathPoseName( i ) ) ) {
			return i;
		}
	}
	return 0;
}

struct deathMotion_t {
	bool lift	= false;
	bool thrown = false;
};

// PM_PickAnim accepts a match on the last retry. Academy's BG_PickAnim
// treats an exhausted retry budget as a failure even on that match.
template<class Draw, class Available> constexpr int NumberedDeath( bool multiplayer, Draw &draw, Available available ) {
	for ( int count = 1; count <= 1000; ++count ) {
		const int pose = 1 + draw( 25 );
		if ( available( pose ) ) {
			return multiplayer && count == 1000 ? 0 : pose;
		}
	}
	return 0;
}

// G_PickDeathAnim reverses the back shoulders only in campaign play.
// Keep the original bounds and short-circuit order for glancing blows.
template<class Draw>
constexpr int RegionalDeathSP( bool academy, hitLoc_t region, int damage, int maximum, float thrown, Draw &draw ) {
	const float speed = thrown < 0 ? -thrown : thrown;
	switch ( region ) {
		case HL_FOOT_RT:
		case HL_FOOT_LT:
		case HL_LEG_RT:
		case HL_LEG_LT: {
			const bool foot = region == HL_FOOT_RT || region == HL_FOOT_LT;
			if ( !draw( 3 ) && thrown < 250 ) {
				if ( foot ) {
					return region == HL_FOOT_RT ? 24 : 25;
				}
				return region == HL_LEG_RT ? 3 : 7;
			}
			if ( ( draw( 2 ) == 0 ) == foot ) {
				return academy && draw( 2 ) ? 16 : 4;
			}
			return 5;
		}
		case HL_BACK:
			if ( speed < 50 || ( speed < 200 && !draw( 4 ) ) ) {
				return draw( 2 ) ? 17 : 10;
			}
			if ( !academy ) {
				return draw( 2 ) ? 5 : 4;
			}
			return !draw( 3 ) ? 4 : !draw( 2 ) ? 5 : 16;
		case HL_CHEST_RT:
		case HL_CHEST_LT:
		case HL_ARM_RT:
		case HL_ARM_LT:
		case HL_HAND_RT:
		case HL_HAND_LT:
		case HL_BACK_LT:
		case HL_BACK_RT: {
			const bool right =
				region == HL_HAND_RT || region == HL_CHEST_RT || region == HL_ARM_RT || region == HL_BACK_LT;
			const int poses[] = { right ? 9 : 11, right ? 3 : 7, right ? 6 : 12, right ? 20 : 21 };
			if ( ( damage <= maximum * 0.25 && draw( 2 ) ) || ( speed < 200 && !draw( 3 ) ) || !draw( 11 ) ) {
				return draw( 2 ) ? poses[ 0 ] : poses[ 3 ];
			}
			if ( ( damage <= maximum * 0.5 && draw( 2 ) ) || !draw( 11 ) ) {
				return poses[ 1 ];
			}
			if ( ( damage <= maximum * 0.75 && draw( 2 ) ) || !draw( 11 ) ) {
				return poses[ 2 ];
			}
			return draw( 2 ) ? ( right ? 8 : 14 ) : poses[ draw( 4 ) ];
		}
		case HL_CHEST:
		case HL_WAIST:
			if ( ( damage <= maximum * 0.25 && draw( 2 ) ) || thrown > -50 ) {
				return draw( 2 ) ? 19 : 18;
			}
			if ( ( damage <= maximum * 0.5 && !draw( 2 ) ) || ( speed < 200 && !draw( 4 ) ) ) {
				return draw( 3 ) ? 2 : draw( 2 ) ? 22 : 23;
			}
			if ( thrown < -300 && draw( 2 ) ) {
				return draw( 2 ) ? DEATH_BACKWARD1 : DEATH_BACKWARD2;
			}
			if ( thrown < -200 && draw( 2 ) ) {
				return 15;
			}
			return !academy && draw( 2 ) ? 16 : 1;
		case HL_HEAD:
			if ( damage <= maximum * 0.5 && draw( 3 ) ) {
				return 17;
			}
			return draw( 3 ) ? 13 : 10;
		default:
			return 0;
	}
}

template<class Draw>
constexpr int RegionalDeathMP( hitLoc_t region, int damage, int maximum, bool moving, bool saber, Draw &draw ) {
	switch ( region ) {
		case HL_FOOT_RT:
		case HL_FOOT_LT:
		case HL_LEG_RT:
		case HL_LEG_LT:
		case HL_BACK:
			if ( ( region == HL_FOOT_RT || region == HL_FOOT_LT ) && saber && !draw( 3 ) ) {
				return 10;
			}
			if ( region == HL_BACK && !moving ) {
				return 17;
			}
			return !draw( 3 ) ? 4 : !draw( 2 ) ? 5 : 15;
		case HL_CHEST_RT:
		case HL_CHEST_LT:
		case HL_ARM_RT:
		case HL_ARM_LT:
		case HL_HAND_RT:
		case HL_HAND_LT:
		case HL_BACK_LT:
		case HL_BACK_RT: {
			const bool right =
				region == HL_HAND_RT || region == HL_CHEST_RT || region == HL_ARM_RT || region == HL_BACK_RT;
			const int poses[] = { right ? 9 : 11, right ? 3 : 7, right ? 6 : 12 };
			if ( damage <= maximum * 0.25 ) {
				return poses[ 0 ];
			}
			if ( damage <= maximum * 0.5 ) {
				return poses[ 1 ];
			}
			if ( damage <= maximum * 0.75 ) {
				return poses[ 2 ];
			}
			return draw( 2 ) ? ( right ? 8 : 14 ) : poses[ draw( 3 ) ];
		}
		case HL_CHEST:
		case HL_WAIST:
			if ( damage <= maximum * 0.25 || !moving ) {
				return draw( 2 ) ? 19 : 18;
			}
			if ( damage <= maximum * 0.5 ) {
				return 2;
			}
			return damage <= maximum * 0.75 ? ( draw( 2 ) ? 16 : 1 ) : 10;
		case HL_HEAD:
			return damage <= maximum * 0.5 ? 17 : 13;
		default:
			return 0;
	}
}

template<class Draw>
constexpr int ThrownDeathSP( bool academy, float speed, float dot, bool cliff, deathMotion_t &motion, Draw &draw ) {
	if ( speed <= 100 ) {
		return 0;
	}
	if ( dot > 0.3 ) {
		if ( cliff ) {
			return DEATH_CLIFF;
		}
		motion.lift			= true;
		motion.thrown		= true;
		const int forward[] = { 4, 4, academy ? 16 : 4, 5, 5, 5, 8, 14 };
		return forward[ draw( 8 ) ];
	}
	if ( dot < -0.3 ) {
		motion.lift	  = true;
		motion.thrown = true;
		if ( speed >= 250 && !draw( 4 ) ) {
			return draw( 2 ) ? DEATH_BACKWARD1 : DEATH_BACKWARD2;
		}
		const int backward[] = { 1, 1, 2, 2, 22, 22, 23, 23 };
		return backward[ draw( 8 ) ];
	}
	motion.lift = cliff;
	return cliff ? DEATH_CLIFF : 0;
}

constexpr int GetupDeath( int remaining, int elapsed, int standing, int crouching, int falling, int crouch,
						  int fallingPose, int lyingPose ) {
	if ( remaining < standing ) {
		return 0;
	}
	if ( remaining < crouching ) {
		return crouch;
	}
	return elapsed > falling ? fallingPose : lyingPose;
}

// G_CheckSpecialDeathAnim changes the orientation at the point where
// the actor starts to lift off the floor. Before impact use a falling pose.
inline int KnockdownDeath( const char *clip, int remaining, int elapsed, float thrown, gameVariant_t variant ) {
	const bool academy = variant == gameVariant_t::JK3SP;
	const int  crouch  = thrown < -150 ? DEATH_BACKWARD1 : DEATH_CROUCHED;
	if ( !strcmp( clip, "BOTH_KNOCKDOWN1" ) ) {
		return elapsed <= 100 ? 0 : remaining > 600 ? DEATH_FALLING_UP : DEATH_LYING_UP;
	}
	if ( !strcmp( clip, "BOTH_KNOCKDOWN2" ) || ( academy && !strcmp( clip, "BOTH_PLAYER_PA_3_FLY" ) ) ) {
		return elapsed <= 700 ? 0 : remaining > 600 ? DEATH_FALLING_UP : DEATH_LYING_UP;
	}
	if ( !strcmp( clip, "BOTH_KNOCKDOWN3" ) ) {
		return elapsed <= 100 ? 0 : remaining > 1300 ? DEATH_FALLING_DN : DEATH_LYING_DN;
	}
	if ( !strcmp( clip, "BOTH_KNOCKDOWN4" ) || ( academy && !strcmp( clip, "BOTH_RELEASED" ) ) ) {
		return elapsed <= 300 ? crouch : remaining > 350 ? DEATH_FALLING_UP : DEATH_LYING_UP;
	}
	if ( !strcmp( clip, "BOTH_KNOCKDOWN5" ) || ( academy && !strcmp( clip, "BOTH_LK_DL_ST_T_SB_1_L" ) ) ) {
		return remaining < 750 ? DEATH_LYING_DN : 0;
	}
	if ( remaining <= 0 ) {
		return 0;
	}
	if ( !strcmp( clip, "BOTH_GETUP1" ) ) {
		return GetupDeath( remaining, elapsed, 350, 800, 450, crouch, DEATH_FALLING_UP, DEATH_LYING_UP );
	}
	if ( !strcmp( clip, "BOTH_GETUP2" ) ) {
		return GetupDeath( remaining, elapsed, 150, 850, 500, crouch, DEATH_FALLING_UP, DEATH_LYING_UP );
	}
	if ( !strcmp( clip, "BOTH_GETUP3" ) ) {
		return GetupDeath( remaining, elapsed, 250, 600, 150, crouch, DEATH_FALLING_DN, DEATH_LYING_DN );
	}
	if ( !strcmp( clip, "BOTH_GETUP4" ) ) {
		return GetupDeath( remaining, elapsed, 250, 600, 850, crouch, DEATH_FALLING_DN, DEATH_LYING_UP );
	}
	if ( !strcmp( clip, "BOTH_GETUP5" ) ) {
		return remaining <= 850 ? 0 : elapsed > 1500 ? DEATH_FALLING_DN : DEATH_LYING_DN;
	}
	if ( variant != gameVariant_t::JK3MP ) {
		if ( !strcmp( clip, "BOTH_GETUP_CROUCH_B1" ) ) {
			return GetupDeath( remaining, elapsed, 0, 800, 400, crouch, DEATH_FALLING_UP, DEATH_LYING_UP );
		}
		if ( !strcmp( clip, "BOTH_GETUP_CROUCH_F1" ) ) {
			return GetupDeath( remaining, elapsed, 0, 800, 150, crouch, DEATH_FALLING_DN, DEATH_LYING_DN );
		}
		if ( !strcmp( clip, "BOTH_FORCE_GETUP_B6" ) ) {
			if ( remaining < 225 ) {
				return 0;
			}
			if ( remaining < 825 ) {
				return remaining < 425 ? crouch : DEATH_FORWARD3;
			}
			return elapsed > 225 ? DEATH_FALLING_UP : DEATH_LYING_UP;
		}
	}
	if ( !strcmp( clip, "BOTH_FORCE_GETUP_B1" ) ) {
		if ( remaining < 725 ) {
			return remaining < 325 ? 0 : DEATH_SPIN_BACK;
		}
		return GetupDeath( remaining, elapsed, 0, 900, 50, crouch, DEATH_FALLING_UP, DEATH_LYING_UP );
	}
	if ( !strcmp( clip, "BOTH_FORCE_GETUP_B2" ) ) {
		if ( remaining < 875 ) {
			return remaining < 575 ? 0 : DEATH_SPIN_BACK;
		}
		return remaining < 900 ? crouch : DEATH_FALLING_UP;
	}
	if ( !strcmp( clip, "BOTH_FORCE_GETUP_B3" ) ) {
		return remaining < 150 ? 0 : remaining < 775 ? DEATH_BACKWARD2 : DEATH_FALLING_UP;
	}
	if ( !strcmp( clip, "BOTH_FORCE_GETUP_B4" ) ) {
		return remaining < 325 ? 0 : elapsed > 150 ? DEATH_FALLING_UP : DEATH_LYING_UP;
	}
	if ( !strcmp( clip, "BOTH_FORCE_GETUP_B5" ) ) {
		if ( remaining < 1025 ) {
			return remaining < 550 ? 0 : DEATH_BACKWARD2;
		}
		return elapsed > 50 ? DEATH_FALLING_UP : DEATH_LYING_UP;
	}
	if ( !strcmp( clip, "BOTH_FORCE_GETUP_F1" ) ) {
		if ( remaining < 750 ) {
			return remaining < 275 ? 0 : 14;
		}
		return elapsed > 100 ? DEATH_FALLING_DN : DEATH_LYING_DN;
	}
	if ( !strcmp( clip, "BOTH_FORCE_GETUP_F2" ) ) {
		return remaining < 1200 ? 0 : elapsed > 225 ? DEATH_FALLING_DN : DEATH_LYING_DN;
	}
	return 0;
}
} // namespace jkx
