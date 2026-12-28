// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/vehicle/Walker.h"
#include "src/game/jkx/jk3/vehicle/Movement.h"

// AT-ST pilot, a single 60 Hz reference frame. The first throttle command
// from rest cannot turn. Forward and reverse use the same yaw authority.
static_assert( jkx::WalkerYawStepJK3MP( 90, 0, 350, 5, 1 ) == 0 );
static_assert( jkx::WalkerYawStepJK3MP( 90, 350, 350, 5, 1 ) == 1.5f );
static_assert( jkx::WalkerYawStepJK3MP( -90, -80, 350, 5, 0.5f ) == -0.75f );
static_assert( jkx::WalkerYawStepJK3MP( 10, 175, 350, 5, 1 ) == 1.0f );
static_assert( jkx::WalkerYawStepJK3MP( -350, -175, 350, 5, 1 ) == 1.0f );
static_assert( jkx::WalkerYawStepJK3MP( 350, 175, 350, 5, 1 ) == -1.0f );
static_assert( jkx::WalkerYawStepJK3MP( -180, 350, 350, 5, 1 ) == -1.5f );
static_assert( jkx::WalkerYawStepJK3MP( 180, 350, 350, 5, 1 ) == 1.5f );

// Brake to idle with acceleration, then reverse using idle deceleration.
static_assert( jkx::VehicleSpeedJK3( 0, 127, 8, 20, 0, -80, 350 ) == 8 );
static_assert( jkx::VehicleSpeedJK3( 8, -127, 8, 20, 0, -80, 350 ) == 0 );
static_assert( jkx::VehicleSpeedJK3( 0, -127, 8, 20, 0, -80, 350 ) == -20 );
static_assert( jkx::VehicleSpeedJK3( -75, -127, 8, 20, 0, -80, 350 ) == -80 );
static_assert( jkx::VehicleSpeedJK3( -10, 0, 8, 20, 0, -80, 350 ) == 0 );
static_assert( jkx::VehicleSpeedJK3( 200, 127, 8, 20, 0, -80, 350 * 0.275f ) == 96.25f );
