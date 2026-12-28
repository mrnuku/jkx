// Copyright (C) 2026 JKX
#include "src/game/jkx/gamesys/ViewOverlay.h"
static_assert( jkx::FadeColor( 0, 0 ) == 0 && jkx::FadeColor( 3000, 2800 ) == 1 );
static_assert( jkx::FadeColor( 3000, 2900 ) == 0.5f && jkx::FadeColor( 3000, 3000 ) == 0 );
static_assert( jkx::ViewExtentMP( 640, 30 ) == 192 && jkx::ViewExtentMP( 480, 51 ) == 244 );
