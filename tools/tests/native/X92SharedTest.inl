// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/Jump.h"
#include "src/game/jkx/mp/MovementSpeed.h"
#include "src/game/jkx/mp/Jump.h"

static_assert( jkx::CantJumpSP( "ATST" ) && jkx::CantJumpSP( "gonk" ) && jkx::CantJumpSP( "mark1" ) &&
			   jkx::CantJumpSP( "mark2" ) && jkx::CantJumpSP( "mouse" ) && jkx::CantJumpSP( "probe" ) &&
			   jkx::CantJumpSP( "protocol" ) && jkx::CantJumpSP( "r2d2" ) && jkx::CantJumpSP( "r5d2" ) &&
			   jkx::CantJumpSP( "seeker" ) && jkx::CantJumpSP( "remote" ) && jkx::CantJumpSP( "sentry" ) );
static_assert( !jkx::CantJumpSP( "jedi" ) && !jkx::CantJumpSP( "interrogator" ) );
static_assert( jkx::ControlledAscentSP( 0, 100, 48, 120, 0.016f, true, 100 ) == 120 );
static_assert( jkx::ControlledAscentSP( 1, 100, 48, 120, 0.016f, true, 100 ) == 246 );
static_assert( jkx::ControlledAscentSP( 1, 100, 48, 120, 0.016f, false, 100 ) == 120 );
static_assert( jkx::ControlledAscentSP( 1, 100, 95, 120, 0.016f, false, 100 ) == 0 );
static_assert( jkx::ControlledAscentSP( 1, 100, 95, -50, 0.016f, true, 100 ) == -50 );

static_assert( jkx::BaseSpeedMP( 250, false, 1.25f, 0, 100, 100 ) == 250 );
static_assert( jkx::BaseSpeedMP( 250, false, 1, 1, 100, 100 ) == 0 );
static_assert( jkx::BaseSpeedMP( 250, false, 1, 1, 100, 101 ) == 250 );
static_assert( jkx::BaseSpeedMP( 250, true, 1, 0, 0, 0 ) == 250 );
static_assert( jkx::BaseSpeedMP( 250, true, 1.25f, 0, 0, 0 ) == 312 );
static_assert( jkx::BaseSpeedMP( 250, true, 0.75f, 0, 0, 0 ) == 187 );
static_assert( !jkx::JumpAscentMP( true, 0, false, false ) && !jkx::JumpAscentMP( true, 0, true, true ) );
