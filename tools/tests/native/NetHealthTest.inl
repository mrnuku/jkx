// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/NetHealth.h"

static_assert( jkx::HackingWidthJK3MP( 2000, 1000, 1000 ) == 50 );
static_assert( jkx::HackingWidthJK3MP( 2000, 1500, 1000 ) == 25 );
static_assert( jkx::HackingWidthJK3MP( 2000, 1980, 1000 ) == 1 );
static_assert( jkx::HackingWidthJK3MP( 2000, 1981, 1000 ) == 0 );
static_assert( jkx::HackingWidthJK3MP( 2000, 999, 1000 ) == 0 );
static_assert( jkx::HackingWidthJK3MP( 2000, 1500, 0 ) == 0 );

static_assert( jkx::ScaleNetHealthJK3MP( 981, 999 ).health == 981 );
static_assert( jkx::ScaleNetHealthJK3MP( 981, 999 ).maximum == 999 );
static_assert( jkx::ScaleNetHealthJK3MP( 999, 1000 ).health == 9 );
static_assert( jkx::ScaleNetHealthJK3MP( 999, 1000 ).maximum == 10 );
static_assert( jkx::ScaleNetHealthJK3MP( 1, 1500 ).health == 1 );
static_assert( jkx::ScaleNetHealthJK3MP( 99, 1200 ).health == 1 );
static_assert( jkx::ScaleNetHealthJK3MP( 0, 1000 ).health == 0 );
static_assert( jkx::ScaleNetHealthJK3MP( -1, 800 ).health == 0 );
static_assert( jkx::ScaleNetHealthJK3MP( -101, 1099 ).health == 0 );
static_assert( jkx::ScaleNetHealthJK3MP( 200, 1099 ).maximum == 10 );
static_assert( jkx::HealthBarWidthJK3MP( jkx::ScaleNetHealthJK3MP( 600, 1200 ) ) == 25.0f );
static_assert( jkx::HealthBarWidthJK3MP( jkx::ScaleNetHealthJK3MP( 1, 1000 ) ) == 5.0f );
static_assert( jkx::HealthBarWidthJK3MP( jkx::ScaleNetHealthJK3MP( 0, 1000 ) ) == 0.0f );
static_assert( jkx::HealthBarWidthJK3MP( jkx::ScaleNetHealthJK3MP( 200, 0 ) ) == 0.0f );
static_assert( jkx::HealthBarWidthJK3MP( jkx::ScaleNetHealthJK3MP( 1100, 1000 ) ) == 0.0f );
static_assert( jkx::HealthBarSideJK3MP( false, 1, 1 ) == 0 );
static_assert( jkx::HealthBarSideJK3MP( true, 0, 2 ) == 0 );
static_assert( jkx::HealthBarSideJK3MP( true, 2, 2 ) == 1 );
static_assert( jkx::HealthBarSideJK3MP( true, 2, 1 ) == -1 );
