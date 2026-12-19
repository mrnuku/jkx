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
