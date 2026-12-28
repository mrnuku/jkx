// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {
// PM_UpdateViewAngles. Outcast recentres as soon as the strafe ends.
// Academy lets a stationary player keep looking around the corner with Use.
constexpr int LeanOffset( gameVariant_t variant, int current, bool thirdPerson, bool use, int right, int forward,
						  int up ) {
	if ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3SP ) {
		return 0;
	}
	if ( use && !thirdPerson && !forward && up <= 0 && right ) {
		return right > 0 ? ( current <= 28 ? current + 4 : 32 ) : ( current >= -28 ? current - 4 : -32 );
	}
	if ( variant == gameVariant_t::JK3SP && use && ( thirdPerson || ( !forward && up <= 0 ) ) ) {
		return current;
	}
	return current > 4 ? current - 4 : current < -4 ? current + 4 : 0;
}

constexpr bool OkayToLeanJK3( bool grounded, bool dodge, bool busy, bool attack, bool moving, bool usingInFront ) {
	return grounded && ( dodge || !busy ) && !attack && !moving && !usingInFront;
}

// Once a dodge has started, switch to its held pose instead of restarting
// the whole animation. A short hold gets 200 extra milliseconds on entry.
constexpr int LeanDodgeTimeJK3( int remaining, bool same, bool toHold ) {
	return same && remaining < 100 ? 100 : toHold && remaining < 200 ? remaining + 200 : remaining;
}

constexpr const char *LeanDirectionJK3( int right, int forward ) {
	return forward > 0	 ? ( right > 0 ? "FR" : "FL" )
		   : forward < 0 ? ( right > 0 ? "BR" : "BL" )
		   : right > 0	 ? "R"
						 : "L";
}
} // namespace jkx
