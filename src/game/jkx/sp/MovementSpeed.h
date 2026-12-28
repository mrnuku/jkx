// Copyright (C) 2026 JKX
#pragma once
#include <string.h>

namespace jkx {
// Both SP versions of PM_GroundTrace keep ordinary uphill motion grounded.
// Knockback can lift the character sooner, but must still separate from the plane.
inline bool GroundKickoff( float upSpeed, float separation, bool knockback ) {
	return separation > 10.0f && ( upSpeed > 100.0f || ( knockback && upSpeed > 0.0f ) );
}

// Academy PM_ClipVelocity prevents grounded players from running up a steep face.
inline bool KeepVerticalSpeed( bool academyGround, float normalUp ) {
	return academyGround && normalUp < 0.7f;
}

// CL_KeyMove uses 64 for walking and 127 for running. Q4 sends a run button instead.
inline float CampaignMoveSpeed( int speed, bool running ) {
	return running ? float( speed ) : speed * ( 64.0f / 127.0f );
}

// Both SP versions of PM_AirMove ignore the return value of PM_CmdScale.
inline float AirWishSpeed( float commandLength, bool running, bool reversing ) {
	return commandLength * ( running ? 1.0f : 64.0f / 127.0f ) * ( reversing ? 1.35f : 1.0f );
}

// PM_GroundSlideOkay only exempts rising acrobatics on upward-facing planes.
inline bool GroundSlideOkay( float normalUp, float speedUp, const char *legs, bool academy ) {
	if ( normalUp <= 0.0f || speedUp <= 0.0f || !legs ) {
		return true;
	}
	if ( !strcmp( legs, "BOTH_WALL_RUN_LEFT" ) || !strcmp( legs, "BOTH_WALL_RUN_RIGHT" ) ||
		 !strcmp( legs, "BOTH_WALL_RUN_LEFT_STOP" ) || !strcmp( legs, "BOTH_WALL_RUN_RIGHT_STOP" ) ) {
		return false;
	}
	if ( academy ) {
		static const char *const moves[] = { "BOTH_FORCEWALLRUNFLIP_START",	  "BOTH_FORCELONGLEAP_START",
											 "BOTH_FORCELONGLEAP_ATTACK",	  "BOTH_FORCELONGLEAP_LAND",
											 "BOTH_FORCEWALLREBOUND_FORWARD", "BOTH_FORCEWALLREBOUND_BACK",
											 "BOTH_FORCEWALLREBOUND_LEFT",	  "BOTH_FORCEWALLREBOUND_RIGHT" };
		for ( const char *move : moves ) {
			if ( !strcmp( legs, move ) ) {
				return false;
			}
		}
	}
	return true;
}

constexpr float groundAccelerate = 12.0f;
constexpr float airAccelerate	 = 4.0f;

// Raven g_active.cpp ClientAlterSpeed. Player speed is integral before the next modifier.
inline int ClientAlterSpeed( int style, bool saberAttack, bool spinning, bool saberInput, bool backward, bool running,
							 bool grounded, bool leaping = false, float saberMoveSpeed = 1.0f, bool recovering = false,
							 bool holdingClient = false, int speed = 250 ) {
	const bool medium = style == 2 || style == 6 || style == 7;
	// Academy checks the held actor before any attack or spin penalty.
	if ( holdingClient ) {
		speed = static_cast<int>( speed * 0.3f );
	} else if ( saberAttack && backward ) {
		if ( style == 1 || medium || style == 3 ) {
			speed = static_cast<int>( speed * ( style == 1 ? 0.75f : medium ? 0.60f : 0.45f ) );
		}
		speed = static_cast<int>( speed * saberMoveSpeed );
	} else if ( !leaping && spinning ) {
		speed = static_cast<int>( ( speed / 2 ) * saberMoveSpeed );
	} else if ( !leaping && saberInput ) {
		if ( medium || style == 3 ) {
			speed = static_cast<int>( speed * ( medium ? 0.85f : 0.70f ) );
		}
		speed = static_cast<int>( speed * saberMoveSpeed );
	}
	if ( backward && running && grounded ) {
		speed = static_cast<int>( speed * 0.75f );
	}
	// Academy applies recovery to integer ps.speed before either hilt.
	return recovering ? static_cast<int>( speed * 0.75f ) : speed;
}
} // namespace jkx
