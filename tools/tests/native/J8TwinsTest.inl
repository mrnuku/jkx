// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3sp/ai/Twins.h"

static_assert( jkx::RoshWaitJK3( 1, 200, true, false ) );
static_assert( jkx::RoshWaitJK3( 73, 200, true, true ) );
static_assert( !jkx::RoshWaitJK3( 73, 200, true, false ) );
static_assert( !jkx::RoshWaitJK3( 1, 200, false, true ) );
static_assert( !jkx::RoshWaitJK3( 200, 200, true, true ) );
static_assert( jkx::KothosHealJK3( 1, 200, 0, 0 ) == 2 );
static_assert( jkx::KothosHealJK3( 1, 200, 1, 4 ) == 8 );
static_assert( jkx::KothosHealJK3( 1, 200, 2, 5 ) == 11 );
static_assert( jkx::KothosHealJK3( 197, 200, 2, 5 ) == 200 );
static_assert( jkx::KothosLockJK3( true, false ) );
static_assert( jkx::KothosLockJK3( false, true ) );
static_assert( !jkx::KothosLockJK3( false, false ) );
