// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/camera/Interface.h"

static_assert( jkx::ScrollLineHeightSP( 20 ) == 30 );
static_assert( jkx::ScrollLineHeightSP( 17 ) == 25 );
static_assert( jkx::ScrollLineHeightSP( 0 ) == 1 );
static_assert( !jkx::ScrollFinishedSP( -89, 3, 30 ) );
static_assert( jkx::ScrollFinishedSP( -90, 3, 30 ) );
static_assert( jkx::ScrollTextY( 24000 ) == 0.f );
static_assert( !jkx::ScrollFinishedSP( int( jkx::ScrollTextY( 25450 ) ), 1, 30 ) );
static_assert( jkx::ScrollFinishedSP( int( jkx::ScrollTextY( 25500 ) ), 1, 30 ) );
