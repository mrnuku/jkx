// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/vehicle/Volley.h"
#include "src/game/jkx/vehicle/Camera.h"
#include "src/game/jkx/jk3/vehicle/Camera.h"
#include "src/game/jkx/jk3mp/vehicle/Camera.h"

// The walker sight height is relative to Raven's origin, not Q4's foot plane.
static_assert( jkx::VehicleOriginHeightJK3( 24 ) + jkx::SightHeightJK3MP( true, 272 ) == 296 );
static_assert( jkx::VehicleOriginHeightJK3( -24 ) + jkx::SightHeightJK3MP( false, 200 ) == 0 );
static_assert( jkx::MuzzleAdvanceJK3SP( 80 ) == 6 && jkx::MuzzleAdvanceJK3SP( -80 ) == -6 );
static_assert( !jkx::DropVehicleLockJK3MP( false, true, 600, 600 ) );
static_assert( jkx::DropVehicleLockJK3MP( false, true, 601, 600 ) );
static_assert( !jkx::DropVehicleLockJK3MP( false, false, 601, 600 ) );
static_assert( jkx::DropVehicleLockJK3MP( true, false, 100, 600 ) );
static_assert( jkx::StrafeRangeJK3MP( 200, -0.5f ) == 250 && jkx::StrafeOffsetJK3MP( 10, -0.5f ) == 50 );
static_assert( jkx::SeatHeight( 0, false ) == 30 && jkx::SeatHeight( 1, false ) == 120 );
static_assert( !jkx::CameraHitJK3MP( 0.025f, 200, 200, 600 ) );
static_assert( jkx::CameraHitJK3MP( 0.03f, 200, 200, 401 ) );
static_assert( !jkx::CameraHitJK3MP( 0.03f, 200, 200, 400 ) );
