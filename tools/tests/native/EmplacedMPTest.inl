// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/vehicle/EmplacedPolicy.h"

// The fuse starts at 3000 ms but the red pass ramps over 3200 ms.
static_assert( jkx::EmplacedWarningRedMP( 4000, 1000, 0 ) == 4 );
static_assert( jkx::EmplacedWarningRedMP( 4000, 2400, -1 ) == 22 );
static_assert( jkx::EmplacedWarningRedMP( 4000, 2400, 1 ) == 53 );
static_assert( jkx::EmplacedWarningRedMP( 4000, 3999, 1 ) == 107 );
static_assert( jkx::EmplacedWarningRedMP( 4000, 4000, 1 ) == 0 );
static_assert( jkx::EmplacedWarningRedMP( -1, 4001, 1 ) == 0 );
static_assert( jkx::EmplacedBarrelDeltaJK2MP( -123 ) == -90 );
static_assert( jkx::EmplacedBarrelDeltaJK2MP( 85 ) == 85 );
static_assert( jkx::EmplacedBarrelDeltaJK2MP( 95 ) == 90 );
static_assert( jkx::EmplacedBarrelDeltaJK2MP( 180 ) == -90 );

static_assert( jkx::EmplacedReachMP( true, 1000, 1000, false, false, false, 42, 64 ) );
static_assert( !jkx::EmplacedUseMP( true, 1000, 1000, false, false, false, 42, 64, -1, 0 ) );
static_assert( !jkx::EmplacedReachMP( true, 1000, 1000, false, false, false, 42, 65 ) );
static_assert( !jkx::EmplacedReachMP( true, 1000, 1000, false, false, true, 42, 64 ) );
static_assert( jkx::EmplacedHealthMP( true ) == 320 );
static_assert( jkx::EmplacedHealthMP( false ) == 800 );
static_assert( jkx::EmplacedUseMP( true, 1000, 1000, true, false, false, 42, 64, -0.2f, 0.6f ) );
static_assert( !jkx::EmplacedUseMP( false, 1000, 1000, true, false, false, 42, 64, -0.2f, 0.6f ) );
static_assert( !jkx::EmplacedUseMP( true, 1000, 1000, false, true, false, 0, 30, 1, 1 ) );
static_assert( !jkx::EmplacedUseMP( true, 999, 1000, false, false, false, 0, 30, 1, 1 ) );
static_assert( !jkx::EmplacedUseMP( false, 1000, 1000, false, false, false, 0, 30, 1, 0.59f ) );
static_assert( !jkx::EmplacedExitMP( true, 0, 32 ) && jkx::EmplacedExitMP( true, 0, 32.1f ) );
static_assert( !jkx::EmplacedExitMP( false, 0, 33 ) && jkx::EmplacedExitMP( false, -1, 0 ) );
static_assert( jkx::EmplacedPitchMP( 50 ) == 40 && jkx::EmplacedPitchMP( -80 ) == -80 );
static_assert( jkx::EmplacedYawMP( true, -61, 60 ) == -60 && jkx::EmplacedYawMP( false, 89, 60 ) == 89 );
static_assert( jkx::EmplacedRespawnMP( 500, true, 600 ) == 5100 );
static_assert( jkx::EmplacedRespawnMP( 500, false, 600 ) == 0 );
static_assert( jkx::EmplacedNextShotMP( 112, 100, 16 ) == 200 );
static_assert( jkx::EmplacedNextShotMP( 400, 200, 16 ) == 500 );
