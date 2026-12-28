// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/vehicle/EmplacedBurst.h"

static_assert( jkx::EmplacedReserve( false, 9 ) == 109 && jkx::EmplacedReserve( false, 10 ) == 10 );
static_assert( jkx::EmplacedReserve( true, 0 ) == 10 && jkx::EmplacedReserve( true, 1 ) == 1 );
static_assert( jkx::EmplacedBurstCount( 0 ) == 1 && jkx::EmplacedBurstCount( 1 ) == 2 &&
			   jkx::EmplacedBurstCount( 2 ) == 2 );
static_assert( jkx::EmplacedShotDelay( 0, false, 1, 200, 800, 0 ) == 350 );
static_assert( jkx::EmplacedShotDelay( 0, false, 0, 200, 800, 0 ) == 1200 );
static_assert( jkx::EmplacedShotDelay( 1, false, 2, 200, 800, 0 ) == 300 );
static_assert( jkx::EmplacedShotDelay( 1, false, 0, 200, 800, -150 ) == 850 );
static_assert( jkx::EmplacedShotDelay( 2, false, 1, 250, 600, 0 ) == 250 );
static_assert( jkx::EmplacedShotDelay( 2, false, 0, 250, 600, 150 ) == 750 );
static_assert( jkx::EmplacedShotDelay( 2, false, 0, 250, 100, -100 ) == 250 );
static_assert( jkx::EmplacedShotDelay( 0, true, 0, 300, 900, 0 ) == 1000 );
static_assert( jkx::EmplacedShotDelay( 2, true, 0, 300, 900, -150 ) == 850 );
