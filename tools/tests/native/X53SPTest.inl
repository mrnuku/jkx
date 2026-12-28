// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3/ai/BeastTiming.h"

static_assert( jkx::BeastRoarReadyJK3( true, 0, 0 ) );
static_assert( !jkx::BeastRoarReadyJK3( true, 1, 15000 ) );
static_assert( !jkx::BeastRoarReadyJK3( false, 5000, 5000 ) );
static_assert( jkx::BeastRoarReadyJK3( false, 5000, 5001 ) );
static_assert( jkx::WampaPaceJK3( false, true, 350, 200 ) == 0 );
static_assert( jkx::WampaPaceJK3( false, true, 351, 200 ) == 1 );
static_assert( jkx::WampaPaceJK3( false, false, 351, 200 ) == 0 );
static_assert( jkx::WampaPaceJK3( false, false, 201, 300 ) == 2 );
static_assert( jkx::WampaPaceJK3( false, false, 100, 300 ) == 0 );
static_assert( jkx::WampaPaceJK3( false, false, 99, 300 ) == 3 );
static_assert( jkx::WampaPaceJK3( true, true, 384, 180 ) == 0 );
static_assert( jkx::WampaPaceJK3( true, true, 385, 180 ) == 1 );
static_assert( jkx::WampaPaceJK3( true, false, 257, 300 ) == 2 );
static_assert( jkx::WampaPaceJK3( true, false, 127, 300 ) == 3 );
