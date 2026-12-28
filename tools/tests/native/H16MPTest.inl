// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Pickup.h"
#include "src/game/jkx/gamesys/ViewOverlay.h"

static_assert( jkx::PickupScaleMP( -1 ) == 1 && jkx::PickupScaleMP( 0 ) == 1 );
static_assert( jkx::PickupScaleMP( 100 ) == 1.5f && jkx::PickupScaleMP( 199 ) > 1.99f );
static_assert( jkx::PickupScaleMP( 200 ) == 1 );
static_assert( !jkx::PickupIconJK3MP( 0 ) && !jkx::PickupIconJK3MP( 48 ) );
static_assert( jkx::PickupIconJK3MP( 1 )[ 0 ] == 's' && jkx::PickupIconJK3MP( 45 )[ 5 ] == 'r' );
static_assert( jkx::PickupIconJK3MP( 46 )[ 4 ] == 'r' && jkx::PickupIconJK3MP( 47 )[ 4 ] == 'b' );
static_assert( jkx::FadeColor( 3000, 2800 ) == 1 && jkx::FadeColor( 3000, 2900 ) == .5f &&
			   jkx::FadeColor( 3000, 3000 ) == 0 );
