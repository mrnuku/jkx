// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/GlassPolygon.h"
#include "src/game/jkx/ai/DroidDeath.h"

static_assert( jkx::GlassLifetime( false, 0 ) == 3500 && jkx::GlassLifetime( false, 1 ) == 4500 );
static_assert( jkx::GlassLifetime( true, 0.5f ) == 6000 );
static_assert( jkx::GlassAlpha( 3400, 4000 ) == 0.15f );
static_assert( jkx::GlassAlpha( 3700, 4000 ) == 0.075f && jkx::GlassAlpha( 4000, 4000 ) == 0 );
static_assert( !jkx::GlassImpact( false, 0.95f ) && jkx::GlassImpact( false, 0.951f ) );
static_assert( !jkx::GlassImpact( true, 1 ) );
static_assert( 24 + jkx::DroidDeathOffset( true ) == 19 && 24 + jkx::DroidDeathOffset( false ) == 14 );
