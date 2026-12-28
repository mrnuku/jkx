// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Jump.h"
#include "src/game/jkx/sp/force/Jump.h"

static_assert( !jkx::JumpDrainDueSP( false, 127, 1000, 0 ) );
static_assert( jkx::JumpDrainDueSP( true, 127, 1016, 0 ) );
static_assert( !jkx::JumpDrainDueSP( true, 127, 1116, 1116 ) );
static_assert( jkx::JumpDrainDueSP( true, 11, 1117, 1116 ) );
static_assert( !jkx::JumpDrainDueSP( true, 10, 1117, 1116 ) );
static_assert( !jkx::JumpHeldSP( 9, false ) && jkx::JumpHeldSP( 10, false ) );
static_assert( !jkx::JumpHeldSP( 10, true ) && jkx::JumpHeldSP( 11, true ) );
static_assert( jkx::ExtendAscentSP( 32, 32, 96, 0 ) );
static_assert( !jkx::ExtendAscentSP( 33, 32, 96, 0 ) );
static_assert( jkx::ExtendAscentSP( 33, 32, 96, 1 ) );
static_assert( !jkx::ExtendAscentSP( 96, 32, 96, 100 ) );
// Fixed PM_CheckJump samples from both campaign and prediction paths.
// At rank one, the campaign stops depleted ascent at 64; MP still coasts.
static_assert( jkx::ControlledAscentSP( 1, 100, 48, 260, 0.016f, true, 1 ) == 246 );
static_assert( jkx::ControlledAscentSP( 2, 100, 96, 260, 0.016f, true, 1 ) == 254.5f );
static_assert( jkx::ControlledAscentSP( 3, 100, 192, 260, 0.016f, true, 1 ) == 267 );
static_assert( jkx::ControlledAscentSP( 1, 100, 64, 260, 0.016f, true, 0 ) == 0 );
static_assert( [] {
	bool active = false;
	return jkx::ForceJumpVelocity( 1, 32, 260, true, 0, active ) == 253 && !active &&
		   jkx::ForceJumpVelocity( 1, 48, 260, true, 1, active ) == 246 && active &&
		   jkx::ForceJumpVelocity( 2, 96, 260, true, 1, active ) == 254.5f &&
		   jkx::ForceJumpVelocity( 3, 192, 260, true, 1, active ) == 267 &&
		   jkx::ForceJumpVelocity( 1, 64, 260, true, 0, active ) == 225 &&
		   jkx::ForceJumpVelocity( 1, 96, 180, true, 1, active ) == 180 &&
		   jkx::ForceJumpVelocity( 1, 48, 260, false, 1, active ) == 260 && active;
}( ) );
static_assert( jkx::JumpCoastSP( 33, 32, 96, 260, 225 ) == 225 );
static_assert( jkx::JumpCoastSP( 63, 32, 96, 200, 225 ) == 200 );
static_assert( jkx::JumpCoastSP( 64, 32, 96, 200, 225 ) == 0 );
static_assert( !jkx::JumpAtCapSP( 0, 94, 200, 0.01f, 96 ) );
static_assert( !jkx::JumpAtCapSP( -24, 93, 200, 0.01f, 96 ) );
static_assert( jkx::JumpAtCapSP( -24, 94, 200, 0.01f, 96 ) );
