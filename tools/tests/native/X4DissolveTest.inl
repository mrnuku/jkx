// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/Burn.h"

static_assert( !jkx::BurnExpired( false, 1999 ) && jkx::BurnExpired( false, 2000 ) );
static_assert( jkx::ReplayBurnMP( 1500, false, 2, 2 ) && !jkx::ReplayBurnMP( 1501, false, 2, 2 ) );
static_assert( !jkx::ReplayBurnMP( -1, false, 2, 2 ) && !jkx::ReplayBurnMP( 0, true, 2, 2 ) );
static_assert( !jkx::ReplayBurnMP( 0, false, 2, 1 ) && !jkx::ReplayBurnMP( 0, false, 0, 0 ) );

// Each split edge contributes one intersection at 75% from burnt to live.
static_assert( jkx::burnAlpha == 0.75f );
static_assert( jkx::BurnFace( 0 ).count == 0 && jkx::BurnFace( 7 ).count == 3 );
static_assert( jkx::BurnFace( 1 ).count == 3 && jkx::BurnFace( 2 ).count == 3 && jkx::BurnFace( 4 ).count == 3 );
static_assert( jkx::BurnFace( 3 ).count == 4 && jkx::BurnFace( 5 ).count == 4 && jkx::BurnFace( 6 ).count == 4 );
static_assert( jkx::BurnFace( 5 ).corners[ 0 ] == 0 && jkx::BurnFace( 5 ).corners[ 1 ] == 3 &&
			   jkx::BurnFace( 5 ).corners[ 2 ] == 4 && jkx::BurnFace( 5 ).corners[ 3 ] == 2 );
