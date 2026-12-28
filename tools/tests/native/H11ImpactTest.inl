// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/ImpactMark.h"

static_assert( jkx::PistolMark( 1 ).Visible( 1200 * 1200 ) );
static_assert( !jkx::PistolMark( 1 ).Visible( 1200 * 1200 + 1 ) );
static_assert( jkx::PistolMark( 2 ).Visible( 1200 * 1200 + 1 ) );
static_assert( jkx::PistolMark( 1 ).Diameter( 0 ) == 11 );
static_assert( jkx::PistolMark( 2 ).Diameter( 0 ) == 13 );
static_assert( jkx::PistolMark( 3 ).Diameter( 1 ) == 17 );
static_assert( jkx::PistolMark( 4 ).Diameter( 0 ) == 15 );
static_assert( jkx::PistolMark( 5 ).Diameter( 1 ) == 19 );
