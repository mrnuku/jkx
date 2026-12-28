// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Grenadier.h"

static_assert( jkx::SpecialistReachedJK3MP( true, false, false, 10001 ) );
static_assert( jkx::SpecialistReachedJK3MP( false, true, true, 10000 ) );
static_assert( !jkx::SpecialistReachedJK3MP( false, true, false, 10000 ) );
static_assert( !jkx::SpecialistReachedJK3MP( false, true, true, 10001 ) );
static_assert( !jkx::GrenadierApproachJK3MP( true, 16384, false, 0, 0 ) );
static_assert( jkx::GrenadierApproachJK3MP( true, 16383, true, 1, 2 ) );
static_assert( !jkx::GrenadierApproachJK3MP( true, 16383, true, 1, 6 ) );
static_assert( !jkx::GrenadierApproachJK3MP( true, 16383, true, 1, 7 ) );
static_assert( jkx::GrenadierApproachJK3MP( true, 16383, true, 2, 7 ) );
static_assert( !jkx::GrenadierApproachJK3MP( false, 1, false, 0, 0 ) );
static_assert( jkx::GrenadierRangeJK3MP( true, 2000000, 1048575 ) );
static_assert( !jkx::GrenadierRangeJK3MP( true, 2000000, 1048576 ) );
static_assert( jkx::GrenadierRangeJK3MP( false, 4096, 0 ) );
static_assert( !jkx::GrenadierRangeJK3MP( false, 4097, 0 ) );
static_assert( jkx::GrenadierFireJK3MP( true, true, true, false, false, true ) );
static_assert( !jkx::GrenadierFireJK3MP( true, true, false, false, false, true ) );
static_assert( !jkx::GrenadierFireJK3MP( true, false, true, false, true, true ) );
static_assert( !jkx::GrenadierFireJK3MP( true, false, true, true, false, true ) );
static_assert( !jkx::GrenadierFireJK3MP( true, false, true, false, false, false ) );
