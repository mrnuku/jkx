// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Behavior.h"

// The MP BSTable omits wait/flee even though the generic dispatcher
// has handlers for these internal states.
static_assert( !jkx::BehaviorSlotJK3MP( 0 ) );
static_assert( !jkx::BehaviorSlotJK3MP( 3 ) );
static_assert( !jkx::BehaviorSlotJK3MP( 11 ) );
static_assert( !jkx::BehaviorSlotJK3MP( 13 ) );
static_assert( jkx::BehaviorSlotJK3MP( 12 ) );
static_assert( jkx::BehaviorSlotJK3MP( 4 ) && jkx::DispatchOrderJK3MP( 4, false ) == 4 );
static_assert( jkx::BehaviorSlotJK3MP( 5 ) && jkx::DispatchOrderJK3MP( 5, false ) == 5 );
static_assert( jkx::BehaviorSlotJK3MP( 8 ) && jkx::DispatchOrderJK3MP( 8, false ) == 8 );
static_assert( jkx::DispatchOrderJK3MP( 4, true ) == 1 );
static_assert( jkx::DispatchOrderJK3MP( 5, true ) == 1 );
static_assert( jkx::DispatchOrderJK3MP( 8, true ) == 1 );
static_assert( jkx::DispatchOrderJK3MP( 7, true ) == 7 );
static_assert( jkx::DroidHeadYawJK3MP( 150, -150, true ) == 30 );
static_assert( jkx::DroidHeadYawJK3MP( 150, -150, false ) == -150 );
static_assert( !jkx::SendDroidLookJK3MP( 0, 0, 1000 ) );
static_assert( jkx::SendDroidLookJK3MP( 0, 10, 0 ) );
static_assert( !jkx::SendDroidLookJK3MP( 10, 10, 499 ) );
static_assert( jkx::SendDroidLookJK3MP( 10, 10, 500 ) );
static_assert( jkx::SendDroidLookJK3MP( 10, 0, 1 ) );
