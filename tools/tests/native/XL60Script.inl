// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/Locomotion.h"

// Outcast overrides each axis independently. Clearing the byte restores the
// AI's command. Academy's new navigation consumes the original moveDir.
static_assert( jkx::NpcCommandAxisSP( false, -127, 0 ) == -127 );
static_assert( jkx::NpcCommandAxisSP( false, -127, 127 ) == 127 );
static_assert( jkx::NpcCommandAxisSP( false, 0, jkx::ScriptCommandByte( 192 ) ) == -64 );
static_assert( jkx::NpcCommandAxisSP( true, -127, 127 ) == -127 );
static_assert( jkx::NpcCommandAxisSP( true, 0, 64 ) == 0 );
static_assert( jkx::ScriptCommandSpeed( 300, true, false, true ) == 225 );
static_assert( jkx::ScriptCommandSpeed( 300, true, false, false ) == 300 );
