#pragma once

#include "../jk2mp/Movement.h"

namespace jkx {
// Raven's PM_ForceJumpingUp excludes a pending ground charge. Once
// levitating, the periodic debit is independent of continued ascent.
constexpr bool JumpAscentMP( bool active, float charge, bool blocked, bool usable ) {
	return ( active || !charge ) && !blocked && usable;
}

// PM_CrashLand sends the adjusted integer severity, not the physical
// impact speed used for the landing effect. Compare integer player
// origins after translating the native feet back into Raven space.
constexpr int JumpLandingMP( float delta, bool crouch, bool feet, bool waist, bool rolled, float takeoff, float landing,
							 int rank ) {
	if ( crouch ) {
		delta *= 2.0f;
	}
	if ( waist ) {
		delta *= 0.25f;
	} else if ( feet ) {
		delta *= 0.5f;
	}
	if ( rolled ) {
		delta /= 3.0f;
	}
	if ( delta <= 7.0f ) {
		return 0;
	}
	const int severity = delta > 600.0f ? 600 : int( delta );
	if ( takeoff == -24.0f || severity <= 8 ) {
		return severity;
	}
	const int drop = int( takeoff + 24 ) - int( landing + 24 );
	if ( drop <= 0 ) {
		return 8;
	}
	const int allowance = int( jumpHeightsMP[ rank >= 0 && rank <= 3 ? rank : 0 ] ) - drop;
	const int reduced	= allowance > 0 ? int( severity - allowance * 0.3 ) : severity;
	return reduced < 8 ? 8 : reduced;
}

constexpr int JumpDamageMP( int severity, bool academy, bool knockedDown, bool siege ) {
	if ( academy && knockedDown ) {
		return severity > 14 ? severity : 0;
	}
	if ( severity <= 44 ) {
		return 0;
	}
	return academy && siege && severity > 60 ? severity : int( severity * 0.16 );
}
}
