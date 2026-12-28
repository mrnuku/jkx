// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/entity/BrushPolicy.h"

static_assert( jkx::BreakableBrushHealth( 0, 0 ) == 10 );
static_assert( jkx::BreakableBrushHealth( 0, 1 ) == 0 );
static_assert( jkx::BreakableBrushHealth( 30, 1 ) == 30 );
static_assert( jkx::BreakableBrushDamage( 0, false, false ) );
static_assert( jkx::BreakableBrushDamage( 16 | 32, true, false ) );
static_assert( !jkx::BreakableBrushDamage( 16 | 32, false, true ) );
static_assert( jkx::BreakableBrushDamage( 32, false, true ) );
static_assert( !jkx::BreakableBrushDamage( 32, true, false ) );
static_assert( jkx::BreakableBrushDelay( 1.5f ) == 1000 );
static_assert( jkx::BreakableBrushDelay( 0.5f ) == 0 );
static_assert( jkx::BreakableBrushDebounce( 101, 2.5f ) == 103 );
static_assert( !jkx::BreakableBrushPain( 102, 103 ) );
static_assert( jkx::BreakableBrushPain( 103, 103 ) );
static_assert( !jkx::BreakableBrushPain( 120, jkx::BreakableBrushDebounce( 101, -1.0f ) ) );
static_assert( jkx::StoneChips( 4 ) && jkx::StoneChips( 5 ) && jkx::StoneChips( 9 ) );
static_assert( !jkx::StoneChips( 6 ) );
