// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/weapon/SaberLock.h"
#include "../../../src/game/jkx/jk3sp/Movement.h"

static_assert( !jkx::CanReboundJK3( 3, 11, 251, 250, 0 ) );
static_assert( jkx::CanReboundJK3( 3, 11, 251, 250, 0, true ) );
static_assert( !jkx::CanReboundJK3( 3, 10, 251, 250, 0, true ) );

static_assert( jkx::SaberLockRangeJK3( -1 ) == 0 );
static_assert( jkx::SaberLockRangeJK3( 2 ) == 2 );
static_assert( jkx::SaberLockRangeJK3( 32768 ) == 32767 );
static_assert( jkx::GuardLockBoundJK3( 0 ) == 1 );
static_assert( jkx::GuardLockBoundJK3( 2 ) == 7 );
static_assert( jkx::GuardLockBoundJK3( 5 ) == 16 );
