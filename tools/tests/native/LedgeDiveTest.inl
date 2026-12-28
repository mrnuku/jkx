// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/combat/Ledge.h"

static_assert( jkx::LedgeFallLevel( 1.0f, 256.0f ) == 2 );
static_assert( jkx::LedgeFallLevel( 0.99f, 253.0f ) == 0 );
static_assert( jkx::LedgeFallLevel( 1.0f, 255.99f ) == 1 );
static_assert( jkx::LedgeFallLevel( 1.0f, 127.99f ) == 0 );
static_assert( jkx::LedgeThrowSpeed( 1000.0f, 0.0f, true ) == 340.0f );
static_assert( jkx::LedgeThrowSpeed( 1000.0f, 100.0f, false ) == 850.0f );
