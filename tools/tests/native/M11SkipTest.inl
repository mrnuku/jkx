// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/camera/Skip.h"

static_assert( jkx::CameraUseSP( true, false, false, false ) );
static_assert( !jkx::CameraUseSP( true, true, true, false ) );
static_assert( !jkx::CameraUseSP( false, true, true, true ) );
static_assert( jkx::CameraUseSP( true, false, true, true ) );
static_assert( !jkx::CameraUseSP( true, false, false, true ) );
static_assert( !jkx::ResetSkipClockSP( false, 0.5f, 0.5f ) );
static_assert( jkx::ResetSkipClockSP( true, 0.5f, 0.5f ) );
static_assert( !jkx::ResetSkipClockSP( true, 0.5f, 0.25f ) );
static_assert( !jkx::ResetSkipClockSP( true, 0, 0.5f ) );
