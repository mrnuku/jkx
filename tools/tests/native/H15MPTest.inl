// Copyright (C) 2026 JKX
#include "src/game/jkx/hud/Vehicle.h"
#include "src/game/jkx/jk3mp/hud/Gauges.h"

static_assert( jkx::GaugeXJK3MP( 560, true, false ) == 532 );
static_assert( jkx::GaugeXJK3MP( 612, false, false ) == 612 );
static_assert( jkx::GaugeXJK3MP( 612, false, true ) == 584 && jkx::GaugeXJK3MP( 612, true, true ) == 556 );
static_assert( jkx::GaugeHeightJK3MP( 0, 100 ) == .1f && jkx::GaugeHeightJK3MP( 50, 100 ) == 50 );
static_assert( jkx::GaugeHeightJK3MP( 100, 100 ) == 100 && jkx::GaugeHeightJK3MP( 101, 100 ) == 0 );
static_assert( jkx::TurboHeightJK3( -1, 200 ) == 0 && jkx::TurboHeightJK3( 99, 200 ) == -6 );
static_assert( jkx::TurboHeightJK3( 200, 200 ) == -14 && jkx::TurboHeightJK3( 1, 0 ) == -14 );
