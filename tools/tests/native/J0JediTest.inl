// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ai/JediSpawn.h"

static_assert( jkx::JediHealthSP( 87, 500, 2, true, true ) == 87 );
static_assert( jkx::JediHealthSP( 0, 0, 2, false, false ) == 100 );
static_assert( jkx::JediHealthSP( 0, 101, 2, false, false ) == 151 );
static_assert( jkx::JediHealthSP( 0, 101, 2, false, false, 0 ) == 101 );
static_assert( jkx::JediHealthSP( 0, 175, 2, true, false ) == 175 );
static_assert( jkx::JediHealthSP( 0, 400, 0, true, true ) == 400 );
static_assert( jkx::JediHealthSP( 0, 250, 0, false, true ) == 188 );
static_assert( jkx::JediHealthSP( 0, 250, 1, false, true ) == 250 );
static_assert( jkx::JediHealthSP( 0, 250, 2, false, true ) == 313 );
static_assert( jkx::JediCloakSP( false, true, false ) );
static_assert( jkx::JediCloakSP( true, true, true ) );
static_assert( !jkx::JediCloakSP( true, true, false ) );
static_assert( !jkx::JediCloakSP( true, false, true ) );
