// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/GlassPolicy.h"
static_assert( jkx::GlassHealth( false, 0, 0 ) == 1 );
static_assert( jkx::GlassHealth( false, 1, 0 ) == 0 );
static_assert( jkx::GlassHealth( true, 1, 0 ) == 1 );
static_assert( jkx::GlassTakesDamage( false, 1, jkx::GlassHealth( false, 1, 20 ) ) );
static_assert( !jkx::GlassTakesDamage( true, 1, 20 ) );
static_assert( jkx::GlassTakesDamage( true, 64, 1 ) );
