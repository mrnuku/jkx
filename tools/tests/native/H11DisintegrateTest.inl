// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/entity/Burn.h"

static_assert( jkx::BurnIntensity( jkx::BurnDistance( 1000, 2024 ) ) == -1 );
static_assert( jkx::BurnIntensity( jkx::BurnDistance( 1000, 2025 ) ) == 0 );
static_assert( jkx::BurnIntensity( jkx::BurnDistance( 1000, 2085 ) ) == 0x6f );
static_assert( jkx::BurnIntensity( jkx::BurnDistance( 1000, 2175 ) ) == 0xaf );
static_assert( jkx::BurnIntensity( jkx::BurnDistance( 1000, 2205 ) ) == 255 );
static_assert( !jkx::BurnShell( true, false ) && jkx::BurnShell( true, true ) );
static_assert( jkx::BurnShell( false, false ) && jkx::BurnShell( false, true ) );
