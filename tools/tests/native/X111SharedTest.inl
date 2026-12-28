// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/entity/StaticVisibility.h"

static_assert( jkx::StaticRangeSquaredJK3SP( 0 ) == 8192.0f * 8192.0f );
static_assert( jkx::StaticRangeSquaredJK3SP( 512 * 512 ) < 8210.0f * 8210.0f );
static_assert( jkx::StaticRangeSquaredJK3SP( 512 * 512 ) >= 8207.0f * 8207.0f );
static_assert( jkx::StaticRangeSquaredJK3MP( 6000, 0 ) == 6000.0f * 6000.0f );
static_assert( jkx::StaticRangeSquaredJK3MP( 4000, 512 ) == 4512.0f * 4512.0f );
static_assert( jkx::StaticSampleOffsetJK3( -48 ) == -47 );
static_assert( jkx::StaticSampleOffsetJK3( 0 ) == 1 );
