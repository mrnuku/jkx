// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/hud/SiegeMenu.h"

static_assert( jkx::SiegeScrollLimitJK3MP( 5 ) == 0 );
static_assert( jkx::SiegeScrollLimitJK3MP( 6 ) == 1 );
static_assert( jkx::SiegeScrollLimitJK3MP( 14 ) == 9 );
static_assert( jkx::SiegeScrollPositionJK3MP( -1, 9 ) == 0 );
static_assert( jkx::SiegeScrollPositionJK3MP( 11, 9 ) == 9 );
static_assert( jkx::SiegeThumbJK3MP( 0, 0 ) == 373 );
static_assert( jkx::SiegeThumbJK3MP( 9, 9 ) == 408 );
static_assert( jkx::SiegeScrollHitJK3MP( 328, 357 ) && jkx::SiegeScrollHitJK3MP( 626, 440 ) );
static_assert( !jkx::SiegeScrollHitJK3MP( 627, 440 ) && !jkx::SiegeScrollHitJK3MP( 627, 441 ) );
