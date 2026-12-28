// Copyright (C) 2026 JKX
#pragma once
#include "../../ai/NPCLoadout.h"
#include "../../common/movement/Ascent.h"

namespace jkx {
// PM_GentCantJump applies to a possessed NPC too, even when jump
// is not being used to leave a scripted remote view.
constexpr bool CantJumpSP( const char *role ) {
	const char *const classes[] = { "atst",		"gonk", "mark1", "mark2",  "mouse",	 "probe",
									"protocol", "r2d2", "r5d2",	 "seeker", "remote", "sentry" };
	for ( const char *name : classes ) {
		if ( NPCNameMatch( role, name ) ) {
			return true;
		}
	}
	return false;
}

// WP_ForcePowerRun runs before PM_CheckJump. The first command to clear
// normal jump height starts levitation, and only a later command pays for it.
constexpr bool JumpDrainDueSP( bool active, int up, int now, int deadline ) {
	return active && up > 10 && now > deadline;
}

constexpr bool JumpHeldSP( int up, bool charged ) {
	// Pmove clears JUMP_HELD below 10. Once the first drain has set
	// forceJumpCharge, stopping levitation locks it out until touchdown.
	return up >= 10 && ( !charged || up > 10 );
}

constexpr bool ExtendAscentSP( float height, float ordinary, float cap, int energy ) {
	return height < cap && ( height <= ordinary || energy > 0 );
}

constexpr float JumpCoastSP( float height, float ordinary, float cap, float speed, float base ) {
	// Without power keep normal jump momentum only with enough headroom.
	return height > ordinary && height < cap - ordinary ? ( speed > base ? base : speed ) : 0.0f;
}

constexpr bool JumpAtCapSP( float start, float height, float speed, float seconds, float cap ) {
	// PM_AirMove tests forceJumpZStart as a sentinel even on release.
	return start != 0.0f && speed > 0.0f && height + speed * seconds >= cap;
}

constexpr float ControlledAscentSP( int rank, float start, float height, float ascent, float seconds, bool extend,
									int energy ) {
	if ( rank < 1 || rank > 3 || ascent <= 0 ) {
		return ascent;
	}
	const float cap = forceJumpHeights[ rank ];
	if ( extend ) {
		ascent = ExtendAscentSP( height, forceJumpHeights[ 0 ], cap, energy )
					 ? ForceAscentSpeed( rank, height )
					 : JumpCoastSP( height, forceJumpHeights[ 0 ], cap, ascent, normalJumpVelocity );
	}
	return JumpAtCapSP( start, height, ascent, seconds, cap ) ? 0.0f : ascent;
}
}
