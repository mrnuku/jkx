// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/hud/MenuCursor.h"
static_assert( jkx::CursorExtent( false, false ) == 48 );
static_assert( jkx::CursorExtent( false, true ) == 48 );
static_assert( jkx::CursorExtent( true, false ) == 48 );
static_assert( jkx::CursorExtent( true, true ) == 40 );
