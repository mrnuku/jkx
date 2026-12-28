// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/script/FramePolicy.h"

static_assert( jkx::FastModelFrameSP( 99, 15 ) == 0 && jkx::FastModelFrameSP( 100, 15 ) == 1 );
static_assert( jkx::FastModelFrameSP( 1499, 15 ) == 14 && jkx::FastModelFrameSP( 1500, 15 ) == 0 );
static_assert( jkx::FastModelFrameSP( 2207, 21 ) == 1 && jkx::FastModelDelaySP( 2207 ) == 93 );
static_assert( jkx::FastModelDelaySP( 2200 ) == 100 );
static_assert( jkx::FastModelFrameSP( 7999, 80 ) == 79 && jkx::FastModelFrameSP( 8000, 80 ) == 0 );
static_assert( jkx::FastModelFrameSP( 7999, 1 ) == 0 && jkx::FastModelFrameSP( 7999, 0 ) == 0 );
