// Copyright (C) 2026 JKX
#pragma once
#include <string.h>

namespace jkx {
// PM_StandingAnim excludes idle variations and cinematic poses. Academy SP
// alone treats the rifle-ready attack pose as standing.
inline bool StandingAnim( const char *clip, bool academySP ) {
	return !strcmp( clip, "BOTH_STAND1" ) || !strcmp( clip, "BOTH_STAND2" ) || !strcmp( clip, "BOTH_STAND3" ) ||
		   !strcmp( clip, "BOTH_STAND4" ) || ( academySP && !strcmp( clip, "BOTH_ATTACK3" ) );
}

inline bool IdleVariation( const char *clip ) {
	return !strcmp( clip, "BOTH_STAND1IDLE1" ) || !strcmp( clip, "BOTH_STAND2IDLE1" ) ||
		   !strcmp( clip, "BOTH_STAND2IDLE2" ) || !strcmp( clip, "BOTH_STAND3IDLE1" ) ||
		   !strcmp( clip, "BOTH_STAND4IDLE1" ) || !strcmp( clip, "BOTH_STAND5IDLE1" );
}

inline const char *IdleClip( const char *stance, bool second ) {
	if ( !strcmp( stance, "BOTH_STAND1" ) ) {
		return "BOTH_STAND1IDLE1";
	}
	if ( !strcmp( stance, "BOTH_STAND2" ) ) {
		return second ? "BOTH_STAND2IDLE2" : "BOTH_STAND2IDLE1";
	}
	if ( !strcmp( stance, "BOTH_STAND3" ) ) {
		return "BOTH_STAND3IDLE1";
	}
	// Academy's STAND5 switch case cannot pass the standing check.
	return nullptr;
}

// PM_TurnAnimForLegsAnim is narrower than PM_GetTurnAnim. Only these
// stances have a looping pelvis override in CG_PlayerAngles.
inline const char *TurnAnimForLegsAnim( const char *legs, bool academy ) {
	if ( !strcmp( legs, "BOTH_STAND1" ) || !strcmp( legs, "BOTH_STAND1IDLE1" ) ) {
		return "BOTH_TURNSTAND1";
	}
	if ( !strcmp( legs, "BOTH_STAND2" ) || !strcmp( legs, "BOTH_STAND2IDLE1" ) || !strcmp( legs, "BOTH_STAND2IDLE2" ) ||
		 !strcmp( legs, "BOTH_SABERFAST_STANCE" ) || !strcmp( legs, "BOTH_SABERSLOW_STANCE" ) ) {
		return "BOTH_TURNSTAND2";
	}
	if ( !strcmp( legs, "BOTH_STAND3" ) || !strcmp( legs, "BOTH_STAND3IDLE1" ) ) {
		return "BOTH_TURNSTAND3";
	}
	if ( !strcmp( legs, "BOTH_STAND4" ) || ( !academy && !strcmp( legs, "BOTH_STAND4IDLE1" ) ) ) {
		return "BOTH_TURNSTAND4";
	}
	if ( !strcmp( legs, "BOTH_STAND5" ) || !strcmp( legs, "BOTH_STAND5IDLE1" ) ) {
		return "BOTH_TURNSTAND5";
	}
	if ( !strcmp( legs, "BOTH_CROUCH1" ) || !strcmp( legs, "BOTH_CROUCH1IDLE" ) ) {
		return "BOTH_TURNCROUCH1";
	}
	return nullptr;
}

constexpr bool IdleDue( int now, int idleTime ) {
	return now - idleTime > 5000;
}

inline void ResetIdleTime( int now, int &idleTime ) {
	// G_CheckClientIdle never shortens a cooldown after interruption.
	if ( idleTime < now ) {
		idleTime = now;
	}
}
} // namespace jkx
