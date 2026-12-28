// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/SpotlightPolicy.h"

static_assert( jkx::SPOTLIGHT_RANGE == 2048.0f );
static_assert( jkx::SPOTLIGHT_INTERVAL == 50 );
static_assert( jkx::SpotlightDetects( 0.0f, 0.0f ) );
static_assert( jkx::SpotlightDetects( 0.5f, 19599.0f ) );
static_assert( !jkx::SpotlightDetects( 0.5f, 19600.0f ) );
static_assert( !jkx::SpotlightDetects( 1.0f, 0.0f ) );
static_assert( jkx::SpotlightLightDistance( 1024.0f ) == 1019.0f );
static_assert( jkx::SpotlightLightDistance( 0.0f ) == -5.0f );
static_assert( jkx::SpotlightBlend( -1 ) == 0.0f );
static_assert( jkx::SpotlightBlend( 25 ) == 0.5f );
static_assert( jkx::SpotlightBlend( 51 ) == 1.0f );
