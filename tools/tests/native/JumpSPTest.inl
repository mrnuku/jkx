// Copyright (C) 2026 JKX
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
static_assert( jkx::JumpSpeedSP( 48, 96, 420, 225 ) == 246 );
static_assert( jkx::JumpSpeedSP( 96, 192, 590, 225 ) == 254.5f );
static_assert( jkx::JumpSpeedSP( 192, 384, 840, 225 ) == 267 );
static_assert( jkx::JumpCoastSP( 33, 32, 96, 260, 225 ) == 225 );
static_assert( jkx::JumpCoastSP( 63, 32, 96, 200, 225 ) == 200 );
static_assert( jkx::JumpCoastSP( 64, 32, 96, 200, 225 ) == 0 );
static_assert( !jkx::JumpAtCapSP( 0, 94, 200, 0.01f, 96 ) );
static_assert( !jkx::JumpAtCapSP( -24, 93, 200, 0.01f, 96 ) );
static_assert( jkx::JumpAtCapSP( -24, 94, 200, 0.01f, 96 ) );
