// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/vehicle/Hyperspace.h"

static_assert( !jkx::InHyperspaceJK3MP( 42, 0 ) );
static_assert( jkx::InHyperspaceJK3MP( 4099, 100 ) && !jkx::InHyperspaceJK3MP( 4100, 100 ) );
static_assert( jkx::HyperTurnJK3MP( -45, 0.1f ) == -9 && jkx::HyperTurnJK3MP( 10, 0.1f ) == 9 );
static_assert( !jkx::HyperAlignedJK3MP( 9, 0.1f ) && jkx::HyperAlignedJK3MP( -8, 0.1f ) );
static_assert( jkx::HyperSpeedJK3MP( 2999, false ) == 0 && jkx::HyperSpeedJK3MP( 2999, true ) == 10000 );
static_assert( jkx::HyperSpeedJK3MP( 3000, false ) > 3466 && jkx::HyperSpeedJK3MP( 3000, true ) < 3467 );
static_assert( jkx::HyperSpeedJK3MP( 4000, false ) == 200 );
