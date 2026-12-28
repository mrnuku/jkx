// Copyright (C) 2026 JKX
#include "src/game/jkx/hud/ControlBinding.h"

// Item_SetTextExtents divides the combined integer width, including
// the single-space caption retained in both campaign controls menus.
static_assert( jkx::BindStatusOffsetSP( 5, 120 ) == -49 );
static_assert( jkx::BindStatusOffsetSP( 5, 121 ) == -50 );
static_assert( jkx::BindStatusOffsetSP( 0, 120 ) == -52 );
