// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Gait.h"

// An enemy can issue a command without a path. A guide's blocked retry
// retains the active goal even though it jumps toward a temporary point.
static_assert( jkx::DirectFocusJK3MP( true, false, false ) );
static_assert( jkx::DirectFocusJK3MP( false, true, true ) );
static_assert( !jkx::DirectFocusJK3MP( false, true, false ) );
static_assert( !jkx::DirectFocusJK3MP( false, false, true ) );
static_assert( jkx::MovingLegsJK3MP( true, false, 127, 0 ) );
static_assert( jkx::MovingLegsJK3MP( true, false, 0, -127 ) );
static_assert( !jkx::MovingLegsJK3MP( true, true, 0, 0 ) );
static_assert( jkx::MovingLegsJK3MP( false, true, 0, 0 ) );
static_assert( !jkx::MovingLegsJK3MP( false, false, 127, 0 ) );
static_assert( jkx::NoclipAcceleration( true ) == 10.0f );
static_assert( jkx::NoclipAcceleration( false ) == 12.0f );
static_assert( jkx::NoclipSpeedJK3MP( 260, 127, 127, 127 ) == 260 );
static_assert( jkx::NoclipSpeedJK3MP( 254, 3, 3, 5 ) == 10 );
static_assert( jkx::NoclipSpeedJK3MP( 260, 0, 0, 127 ) == 0 );
