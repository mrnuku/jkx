// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/TurretPolicy.h"

static_assert( jkx::TurretPitch( true, 12 ) == -12 && jkx::TurretPitch( false, 12 ) == 12 );

static_assert( jkx::TurretIntervalSP( 0, false, 0.0f ) == 150 );
static_assert( jkx::TurretIntervalSP( 0, false, 0.999f ) == 204 );
static_assert( jkx::TurretIntervalSP( 0, true, 0.2f ) == 500 );
static_assert( jkx::TurretIntervalSP( 780, true, 0.9f ) == 780 );
static_assert( jkx::TurretIntervalSP( 77, false, 0.5f ) == 77 );
static_assert( !jkx::TurretFireReady( 1500, 100, 100 + jkx::TURRET_FIRE_DELAY ) );
static_assert( !jkx::TurretFireReady( 1501, 1501, 1500 ) );
static_assert( jkx::TurretFireReady( 1502, 1501, 1500 ) );
static_assert( jkx::TurretDisruptedUntil( 300, 0.75f ) == 1475 );
static_assert( jkx::TurretDisruptedUntil( 300, 0.75f, 2000 ) == 2675 );
static_assert( jkx::TurretLossDeadline( 500, 0.5f ) == 2575 );
static_assert( jkx::TurretEyeOffset( true, true ) == -15 && jkx::TurretEyeOffset( true, false ) == -15 );
static_assert( jkx::TurretEyeOffset( false, true ) == 5 && jkx::TurretEyeOffset( false, false ) == -5 );
static_assert( !jkx::TurretRetaliatesSP( false, false ) && !jkx::TurretRetaliatesSP( true, true ) );
static_assert( jkx::TurretRetaliatesSP( true, false ) );
