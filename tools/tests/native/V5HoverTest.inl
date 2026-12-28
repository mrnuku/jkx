// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/vehicle/Hover.h"
static_assert( jkx::HoverLiftJK3( false, 0.3f ) == 0.0f );
static_assert( jkx::HoverLiftJK3( true, 0.25f ) == 0.875f );
static_assert( jkx::HoverLiftJK3( true, 0.5f ) == 0.5f );
static_assert( jkx::HoverLiftJK3( true, 0.75f ) == 0.25f );
static_assert( jkx::HoverAccelerationJK3( false, 200, 100, 4, 0.125f ) == 0 );
static_assert( jkx::HoverAccelerationJK3( true, 200, 100, 4, 0.125f ) == -50 );
static_assert( jkx::HoverAccelerationJK3( true, 110, 100, 4, 0.125f ) == -10 );
static_assert( jkx::HoverAccelerationJK3( false, -100, 100, 4, 0.125f ) == 67.5f );
static_assert( jkx::HoverAccelerationJK3( true, 95, 100, 4, 0.125f ) == 5 );
static_assert( jkx::WaterLiftJK3( 1, 50, 30, 12 ) == 2 );
static_assert( jkx::WaterLiftJK3( 1, 50, 30, 1 ) == 0 );
static_assert( jkx::WaterLiftJK3( 0, 50, 30, 25 ) == 0 );
