// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/ai/AttackRoll.h"

static_assert( jkx::RollClearanceJK3( true, false, false ) );
static_assert( !jkx::RollClearanceJK3( true, true, true ) );
static_assert( !jkx::RollClearanceJK3( false, false, false ) );
static_assert( jkx::RollClearanceJK3( false, false, true ) );

static_assert( jkx::AttackRollChoicesJK3( true, true, 2 ) == 0 );
static_assert( jkx::AttackRollChoicesJK3( false, false, 2 ) == 0 );
static_assert( jkx::AttackRollChoicesJK3( false, true, 0 ) == 4 );
static_assert( jkx::AttackRollChoicesJK3( false, true, 1 ) == 3 );
static_assert( jkx::AttackRollChoicesJK3( false, true, 2 ) == 2 );
static_assert( jkx::AttackRollTargetJK3( 31.99f, 16383, 30, -90 ) );
static_assert( jkx::AttackRollTargetJK3( -31.99f, 16383, -30, 90 ) );
static_assert( !jkx::AttackRollTargetJK3( -32, 0, 0, 0 ) );
static_assert( !jkx::AttackRollTargetJK3( 32, 0, 0, 0 ) );
static_assert( !jkx::AttackRollTargetJK3( 0, 16384, 0, 0 ) );
static_assert( !jkx::AttackRollTargetJK3( 0, 0, 30.1f, 0 ) );
static_assert( !jkx::AttackRollTargetJK3( 0, 0, -30.1f, 0 ) );
static_assert( !jkx::AttackRollTargetJK3( 0, 0, 0, -90.1f ) );
static_assert( !jkx::AttackRollTargetJK3( 0, 0, 0, 90.1f ) );
