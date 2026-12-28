// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Jedi.h"
#include "src/game/jkx/ai/JediDirection.h"

static_assert( jkx::JediRemainingAxisJK3MP( 0 ) == 0 );
static_assert( jkx::JediRemainingAxisJK3MP( -1 ) == -127 );
static_assert( jkx::JediRemainingAxisJK3MP( 47 ) == 127 );
static_assert( jkx::JediUnsafeAxisJK3MP( 95, false ) == 0 );
static_assert( jkx::JediUnsafeAxisJK3MP( 95, true ) == -95 );
static_assert( jkx::JediUnsafeAxisJK3MP( -127, true ) == 127 );
static_assert( jkx::JediWalkAxisJK3MP( -127, 90 ) == -64 );
static_assert( jkx::JediWalkAxisJK3MP( 65, 48 ) == 48 );
static_assert( jkx::JediWalkAxisJK3MP( -64, 48 ) == -64 );
static_assert( jkx::JediStrafeCommand( 150, 90, true, false ) == -127 );
static_assert( jkx::JediStrafeCommand( 151, 90, true, false ) == 0 );
static_assert( jkx::JediStrafeCommand( 30, 90, false, true ) == 127 );
static_assert( jkx::JediStrafeCommand( 29, 90, false, true ) == 0 );
static_assert( jkx::JediStrafeCommand( 359, 1, true, false ) == 0 );
