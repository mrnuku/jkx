// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/TurretMPPolicy.h"

static_assert( jkx::TurretAimHeightMP( 64.0f ) == 44.0f );
static_assert( jkx::TurretAimHeightMP( 40.0f ) == 32.0f );

static_assert( jkx::TurretSettingsMP( jkx::TURRET_G2 ).damage == 5 );
static_assert( jkx::TurretSettingsMP( jkx::TURRET_TURBO ).shotSpeed == 20000 );
static_assert( jkx::TurretSettingsMP( jkx::TURRET_HOTH ).health == 3000 );
static_assert( jkx::TurretIntervalMP( jkx::TURRET_HOTH, 0.5f ) == 327 );
static_assert( jkx::TurretIntervalMP( jkx::TURRET_G2, 0.5f ) == 177 );
static_assert( jkx::TurretIntervalMP( jkx::TURRET_TURBO, 0.5f ) == 1000 );
static_assert( jkx::TurretSplashRadiusMP( jkx::TURRET_G2, 10, 25 ) == 10 );
static_assert( jkx::TurretSplashRadiusMP( jkx::TURRET_TURBO, 200, 500 ) == 500 );
static_assert( jkx::TurretSplashRadiusMP( jkx::TURRET_HOTH, 100, 128 ) == 100 );
static_assert( jkx::TurretRespawnMP( jkx::TURRET_TURBO, 12, 100, 1000 ) == 0 );
static_assert( jkx::TurretRespawnMP( jkx::TURRET_G2, 4, 100, 0 ) == 20100 );
static_assert( jkx::TurretRespawnMP( jkx::TURRET_G2, 6, 100, 1000 ) == 1100 );
static_assert( jkx::TurretRespawnMP( jkx::TURRET_G2, 2, 100, 1000 ) == 0 );
static_assert( jkx::TurretCandidateMP( 50, 25, true, false ) );
static_assert( !jkx::TurretCandidateMP( 50, 25, true, true ) );
static_assert( jkx::TurretCandidateMP( 10, 25, false, true ) );
static_assert( !jkx::TurretFireReady( 2350, 100, jkx::TurretDisruptedUntil( 100, 0.5f, 2000 ) ) );
static_assert( jkx::TurretFireReady( 2351, 100, jkx::TurretDisruptedUntil( 100, 0.5f, 2000 ) ) );
