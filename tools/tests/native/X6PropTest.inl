// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/entity/PropScale.h"

static_assert( jkx::PropScaleJK3MP( 150, false, false, 0 ) == 1.5f );
static_assert( jkx::PropScaleJK3MP( 150, true, false, 0 ) == 1.f );
static_assert( jkx::PropScaleJK3MP( 75, true, true, 150.9f ) == .5f );
static_assert( jkx::PropScaleJK3MP( 0, true, true, 50 ) == 2.f );
static_assert( jkx::PropScaleJK3MP( 1024, true, true, 0 ) == 1.f );
static_assert( jkx::PropScaleJK3MP( 1023, true, true, 1200 ) == 1.f );
static_assert( jkx::PropSourceSurfacesJK3MP( 5, 4 ) == 3 );
static_assert( jkx::PropSourceSurfacesJK3MP( 5, 0 ) == 5 );
static_assert( jkx::PropSourceSurfacesJK3MP( 4, 3 ) == 0 );
