// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/BrushPolicy.h"
#include "../../../src/game/jkx/jk3mp/SiegeItemPolicy.h"
#include "../../../src/game/jkx/entity/BrushPain.h"

static_assert( jkx::HeavyBrushHitMP( true, true, false ) );
static_assert( !jkx::HeavyBrushHitMP( true, true, true ) );
static_assert( jkx::HeavyBrushHitMP( false, true, true ) );
static_assert( jkx::HeavyBrushHitMP( true, false, true ) );
static_assert( !jkx::BreakableBrushPain( 200, jkx::BreakableBrushDebounce( 100, -1.0f ) ) );
static_assert( !jkx::BreakableBrushPain( 119, jkx::BreakableBrushDebounce( 100, 20.0f ) ) );
static_assert( jkx::BreakableBrushPain( 120, jkx::BreakableBrushDebounce( 100, 20.0f ) ) );
static_assert( !jkx::SiegeReturnDue( 1000 + jkx::siegeReturnDelayMP, 21000 ) );
static_assert( jkx::SiegeReturnDue( 1000 + jkx::siegeReturnDelayMP, 21001 ) );
static_assert( !jkx::SiegeReturnDue( 0, 21001 ) );
static_assert( jkx::SiegeItemCharge( 499, 500, 4, 200, 201 ) == 500 );
static_assert( jkx::SiegeItemCharge( 0, 500, 4, 200, 201 ) == 0 );
