// Copyright (C) 2026 JKX
#pragma once

#include "JumpMove.h"

namespace jkx {
// Raven's PM_ForceJumpingUp excludes a pending ground charge. Once
// levitating, the periodic debit is independent of continued ascent.
constexpr bool JumpAscentMP( bool active, float charge, bool blocked, bool usable ) {
	return ( active || !charge ) && !blocked && usable;
}

constexpr float ForceJumpVelocity( int rank, float height, float speed, bool held, int power, bool &levitating ) {
	// Releasing jump clears PMF_JUMP_HELD before PM_ForceJumpingUp.
	if ( !held || rank < 1 || rank > 3 || speed <= 0 || height < 0 ) {
		return speed;
	}
	if ( height >= forceJumpHeights[ rank ] || ( height > forceJumpHeights[ 0 ] && !power ) ) {
		return speed > normalJumpVelocity ? normalJumpVelocity : speed;
	}
	if ( height > forceJumpHeights[ 0 ] ) {
		levitating = true;
	}
	return ForceAscentSpeed( rank, height );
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
	const int allowance = int( forceJumpHeights[ rank >= 0 && rank <= 3 ? rank : 0 ] ) - drop;
	const int reduced	= allowance > 0 ? int( severity - allowance * 0.3 ) : severity;
	return reduced < 8 ? 8 : reduced;
}

enum class fallCueMP_t {
	None,
	Land,
	Object,
	Splat,
	VoiceSplat
};

// Both DoFall implementations use a separate threshold for corpses.
// Only Academy treats a live knockdown as another unbraced impact.
constexpr fallCueMP_t FallCueMP( int severity, bool dead, bool academyKnockdown ) {
	if ( severity <= 0 ) {
		return fallCueMP_t::None;
	}
	if ( dead || academyKnockdown ) {
		return severity > ( dead ? 25 : 14 ) ? fallCueMP_t::Splat : fallCueMP_t::Object;
	}
	return severity > 44 ? fallCueMP_t::VoiceSplat : fallCueMP_t::Land;
}

constexpr int JumpDamageMP( int severity, bool academy, bool knockedDown, bool siege, int dmflags = 0 ) {
	// ClientEvents checks DF_NO_FALLING before either damage threshold.
	// The separate DoFall sound and view response still use the severity.
	constexpr int DF_NO_FALLING = 8;
	if ( dmflags & DF_NO_FALLING ) {
		return 0;
	}
	if ( academy && knockedDown ) {
		return severity > 14 ? severity : 0;
	}
	if ( severity <= 44 ) {
		return 0;
	}
	return academy && siege && severity > 60 ? severity : int( severity * 0.16 );
}
}
