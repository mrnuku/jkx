// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/weapon/SpecialContactPolicy.h"

// G_CanBeEnemy isolates a private duel before consulting friendly fire.
static_assert( jkx::GrappleEnemyMP( true, false, true, true, false ) );
static_assert( !jkx::GrappleEnemyMP( true, true, false, false, true ) );
static_assert( !jkx::GrappleEnemyMP( false, false, true, true, false ) );
static_assert( jkx::GrappleEnemyMP( false, false, true, true, true ) );
static_assert( jkx::GrapplePairIntactMP( true, true, -3.99f, 64 * 64 ) );
static_assert( !jkx::GrapplePairIntactMP( true, true, 4.0f, 16 ) );
static_assert( !jkx::GrapplePairIntactMP( true, true, 0, 64 * 64 + 1 ) );
static_assert( !jkx::GrapplePairIntactMP( false, true, 0, 16 ) );
static_assert( !jkx::GrapplePairIntactMP( true, false, 0, 16 ) );
static_assert( jkx::GrappleBeatMP( 1, 2, 1299 ) == 30 );
static_assert( jkx::GrappleBeatMP( 2, 1, 1999 ) == -1 );
static_assert( jkx::GrappleBeatMP( 2, 2, 1000 ) == 0 );
static_assert( jkx::GrappleBeatMP( 2, 2, 999 ) == 30 );
