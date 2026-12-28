// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"
#include <string.h>

namespace jkx {
inline const char *SwimGaitMP( gameVariant_t variant, float speed ) {
	if ( variant == gameVariant_t::JK2MP ) {
		return "BOTH_SWIM1";
	}
	return speed > 60.0f ? "BOTH_SWIMFORWARD" : "BOTH_SWIM_IDLE1";
}

// PM_WalkingAnim has a closed list. WALKTORUN1 really is both a walk
// and a run in Outcast SP. Outcast MP has no general walking predicate.
inline bool WalkingAnim( const char *clip, gameVariant_t variant ) {
	if ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::NONE ) {
		return false;
	}
	if ( !strcmp( clip, "BOTH_WALK1" ) || !strcmp( clip, "BOTH_WALK2" ) || !strcmp( clip, "BOTH_WALK5" ) ||
		 !strcmp( clip, "BOTH_WALK6" ) || !strcmp( clip, "BOTH_WALK7" ) || !strcmp( clip, "BOTH_WALKBACK1" ) ||
		 !strcmp( clip, "BOTH_WALKBACK2" ) ) {
		return true;
	}
	if ( variant == gameVariant_t::JK2SP ) {
		return !strcmp( clip, "BOTH_WALK3" ) || !strcmp( clip, "BOTH_WALK4" ) || !strcmp( clip, "BOTH_WALKTORUN1" );
	}
	return !strcmp( clip, "BOTH_WALK_DUAL" ) || !strcmp( clip, "BOTH_WALK_STAFF" ) ||
		   !strcmp( clip, "BOTH_WALKBACK_DUAL" ) || !strcmp( clip, "BOTH_WALKBACK_STAFF" );
}

inline bool RunningAnim( const char *clip, gameVariant_t variant ) {
	if ( variant == gameVariant_t::NONE ) {
		return false;
	}
	if ( !strcmp( clip, "BOTH_RUN1" ) || !strcmp( clip, "BOTH_RUN2" ) || !strcmp( clip, "BOTH_RUNBACK1" ) ||
		 !strcmp( clip, "BOTH_RUNBACK2" ) ) {
		return true;
	}
	if ( variant == gameVariant_t::JK2MP ) {
		return !strcmp( clip, "BOTH_RUNAWAY1" );
	}
	if ( !strcmp( clip, "BOTH_RUN1START" ) || !strcmp( clip, "BOTH_RUN1STOP" ) ||
		 !strcmp( clip, "BOTH_RUNSTRAFE_LEFT1" ) || !strcmp( clip, "BOTH_RUNSTRAFE_RIGHT1" ) ) {
		return true;
	}
	if ( variant == gameVariant_t::JK2SP ) {
		return !strcmp( clip, "BOTH_WALKTORUN1" ) || !strcmp( clip, "BOTH_RUNINJURED1" ) ||
			   !strcmp( clip, "BOTH_RUNAWAY1" );
	}
	return !strcmp( clip, "BOTH_RUN_STAFF" ) || !strcmp( clip, "BOTH_RUN_DUAL" ) ||
		   !strcmp( clip, "BOTH_RUNBACK_STAFF" ) ||
		   !strcmp( clip, variant == gameVariant_t::JK3MP ? "BOTH_RUNBACK_DUAL" : "BOTH_RUN4" );
}

// The backwards branch of PM_Footsteps never requests RUNBACK_STAFF
// or RUNBACK_DUAL. Keep those authored poses outside the gait selector.
inline bool BackwardSaberGaitJK3SP( const char *clip ) {
	return !strcmp( clip, "BOTH_WALKBACK1" ) || !strcmp( clip, "BOTH_WALKBACK2" ) ||
		   !strcmp( clip, "BOTH_WALKBACK_DUAL" ) || !strcmp( clip, "BOTH_WALKBACK_STAFF" ) ||
		   !strcmp( clip, "BOTH_RUNBACK1" ) || !strcmp( clip, "BOTH_RUNBACK2" );
}

// Academy PM_Footsteps selects RUNBACK2 even with the staff.
constexpr const char *SaberGaitJK3( int style, bool running, bool backward ) {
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

// Raven PM_Footsteps follows stored blade state even after switching
// to a gun. OpenJK's fix gates all four directions on WP_SABER, with
// its separate WP_MELEE forward-walk exception retained in legacy mode.
constexpr bool UseSaberGaitJK3MP( bool fixed, bool saber, bool melee, bool running, bool backward ) {
	if ( !running && !backward && melee ) {
		return false;
	}
	return saber || !fixed;
}

constexpr const char *WeaponGait( gameVariant_t variant, bool lit, int style, bool running, bool backward,
								  bool npc = false, bool speed = false, bool second = true ) {
	if ( lit && ( variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP ) ) {
		if ( variant == gameVariant_t::JK3MP ) {
			if ( !second ) {
				style = 2;
			} else if ( style == 7 && speed && running && !backward ) {
				return "BOTH_RUN1";
			}
		}
		return SaberGaitJK3( style, running, backward );
	}
	if ( backward ) {
		return running ? "BOTH_RUNBACK1" : "BOTH_WALKBACK1";
	}
	if ( lit && variant == gameVariant_t::JK2SP ) {
		// Kyle walks with WALK1. Only a saber NPC uses WALK2.
		return running ? "BOTH_RUN2" : npc ? "BOTH_WALK2" : "BOTH_WALK1";
	}
	return running ? "BOTH_RUN1" : "BOTH_WALK1";
}

// PM_WeaponLightsaber copies a smaller set than PM_RunningAnim or
// PM_WalkingAnim. A backward staff run qualifies but RUNBACK_DUAL does not.
inline bool SaberTorsoGait( const char *clip, gameVariant_t variant ) {
	if ( !strcmp( clip, "BOTH_WALK1" ) || !strcmp( clip, "BOTH_WALK2" ) || !strcmp( clip, "BOTH_RUN2" ) ) {
		return true;
	}
	if ( variant != gameVariant_t::JK3SP && variant != gameVariant_t::JK3MP ) {
		return false;
	}
	return !strcmp( clip, "BOTH_WALK_STAFF" ) || !strcmp( clip, "BOTH_WALK_DUAL" ) ||
		   !strcmp( clip, "BOTH_WALKBACK1" ) || !strcmp( clip, "BOTH_WALKBACK2" ) ||
		   !strcmp( clip, "BOTH_WALKBACK_STAFF" ) || !strcmp( clip, "BOTH_WALKBACK_DUAL" ) ||
		   !strcmp( clip, "BOTH_RUN1" ) || !strcmp( clip, "BOTH_RUN_STAFF" ) || !strcmp( clip, "BOTH_RUN_DUAL" ) ||
		   !strcmp( clip, "BOTH_RUNBACK1" ) || !strcmp( clip, "BOTH_RUNBACK2" ) ||
		   !strcmp( clip, "BOTH_RUNBACK_STAFF" );
}

// CG_PlayerAnimation accelerates legs independently. Academy restricts
// Speed to walk and run clips. The torso does not inherit the leg rate.
inline float LegSpeedMP( const char *clip, gameVariant_t variant, bool speed ) {
	return speed && ( variant == gameVariant_t::JK2MP ||
					  ( variant == gameVariant_t::JK3MP &&
						( WalkingAnim( clip, variant ) || RunningAnim( clip, variant ) ) ) )
			   ? 1.7f
			   : 1.0f;
}
} // namespace jkx
