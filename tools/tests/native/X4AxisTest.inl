// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/ArenaGear.h"

static_assert( jkx::CarriedFlagPitchMP( -90 ) == 15 );
static_assert( jkx::CarriedFlagPitchMP( 0 ) == -30 );
static_assert( jkx::CarriedFlagPitchMP( 90 ) == -75 );
