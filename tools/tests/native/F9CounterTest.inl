// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/Counter.h"

// Height zero is the release's inactive forceJumpZStart sentinel.
static_assert( jkx::GripJumpingSP( true, -80.0f, false, 0.0f ) );
static_assert( !jkx::GripJumpingSP( true, 0.0f, true, 100.0f ) );
static_assert( jkx::GripJumpingSP( false, 0.0f, true, 100.0f ) );
static_assert( !jkx::GripJumpingSP( false, 0.0f, false, 100.0f ) );
static_assert( !jkx::GripJumpingSP( false, 0.0f, true, 0.0f ) );
static_assert( jkx::CounterGlowSP( false, false ) && !jkx::CounterGlowSP( true, false ) &&
			   !jkx::CounterGlowSP( false, true ) );
static_assert( jkx::LightningParrySP( true, true, true, false, false ) );
static_assert( !jkx::LightningParrySP( false, true, true, false, false ) );
static_assert( !jkx::LightningParrySP( true, false, true, false, false ) );
static_assert( !jkx::LightningParrySP( true, true, false, false, false ) );
static_assert( !jkx::LightningParrySP( true, true, true, true, false ) );
static_assert( !jkx::LightningParrySP( true, true, true, false, true ) );
static_assert( jkx::LightningAbsorbedSP( 7, -1 ) == 7 && jkx::LightningAbsorbedSP( 7, 0 ) == 0 &&
			   jkx::LightningAbsorbedSP( 7, 1 ) == 1 && jkx::LightningAbsorbedSP( 7, 2 ) == 3 &&
			   jkx::LightningAbsorbedSP( 7, 3 ) == 7 );
static_assert( jkx::LightningShockTimeSP( false, false ) == 500 && jkx::LightningShockTimeSP( false, true ) == 4000 &&
			   jkx::LightningShockTimeSP( true, false ) == 4000 );
