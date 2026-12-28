// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/ai/ForceCounter.h"

static_assert( jkx::LockStopsThrowSP( false, false, 3, 1 ) );
static_assert( jkx::LockStopsThrowSP( true, true, 3, 1 ) );
static_assert( jkx::LockStopsThrowSP( true, false, 3, 3 ) );
static_assert( !jkx::LockStopsThrowSP( true, false, 3, 2 ) );
static_assert( !jkx::RunningCounterSP( false, true, false, 10000, 2, 2 ) );
static_assert( jkx::RunningCounterSP( false, true, false, 10001, 2, 2 ) );
static_assert( !jkx::RunningCounterSP( false, false, true, 10001, 3, 3 ) );
static_assert( jkx::RunningCounterSP( true, false, true, 0, 1, 3 ) );
static_assert( jkx::CounterGrabSP( true, false, false, 3, true, true ) );
static_assert( !jkx::CounterGrabSP( false, true, true, 1, true, true ) );
static_assert( jkx::CounterGrabSP( false, true, true, 1, false, true ) );
static_assert( !jkx::CounterGrabSP( false, true, true, 2, false, false ) );
static_assert( !jkx::CounterGrabSP( false, false, true, 1, false, false ) );
static_assert( !jkx::CounterSecondRollSP( false, 1 ) && jkx::CounterSecondRollSP( true, 1 ) );
static_assert( !jkx::CounterSecondRollSP( true, 0 ) && !jkx::CounterSecondRollSP( true, 2 ) );
static_assert( jkx::CounterFallsSP( false, false, false, 3, 2, 0 ) );
static_assert( !jkx::CounterFallsSP( false, false, true, 3, 2, 0 ) );
static_assert( !jkx::CounterFallsSP( false, false, false, 3, 3, 0 ) );
static_assert( jkx::CounterFallsSP( true, true, false, 1, 3, 1 ) );
static_assert( jkx::CounterFallPoseSP( false, false, 0.2f, true ) == 2 );
static_assert( jkx::CounterFallPoseSP( false, true, 0.2f, true ) == 3 );
static_assert( jkx::CounterFallPoseSP( false, true, 0.3f, false ) == 1 );
static_assert( jkx::CounterFallPoseSP( true, true, 0.3f, true ) == 4 );
