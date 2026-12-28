// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/camera/Interface.h"

static_assert( jkx::CameraBarsSP( false, true, 0 ).alpha == 0.f );
static_assert( jkx::CameraBarsSP( false, true, 500 ).top == 24.f );
static_assert( jkx::CameraBarsSP( false, true, 1500 ).bottom == 48.f );
static_assert( jkx::CameraBarsSP( true, true, 1000 ).top == 56.f );
static_assert( jkx::CameraBarsSP( true, true, 1000 ).bottom == 80.f );
static_assert( jkx::CameraBarsSP( true, false, 0 ).bottom == 48.f );
static_assert( jkx::CameraBarsSP( true, false, 500 ).alpha == .5f );
static_assert( jkx::CameraBarsSP( true, false, 1000 ).top == 0.f );
static_assert( jkx::ScrollTextY( 50 ) == 479.f );
static_assert( !jkx::ShowCenterTextSP( 20, 3000, true ) );
static_assert( jkx::ShowCenterTextSP( 2999, 3000, false ) );
static_assert( !jkx::ShowCenterTextSP( 3000, 3000, false ) );
