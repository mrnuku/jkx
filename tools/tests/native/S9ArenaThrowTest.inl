// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/ThrowPolicy.h"
#include "src/game/jkx/force/ThrowImpulse.h"

static_assert( jkx::KnockDownableJK3MP( false, false ) );
static_assert( !jkx::KnockDownableJK3MP( true, false ) );
static_assert( !jkx::KnockDownableJK3MP( false, true ) );
static_assert( jkx::ThrowDeadlineJK3MP( 100, 0, 0 ) == 0 );
static_assert( jkx::ThrowDeadlineJK3MP( 100, 0, jkx::ThrowHoldSP( 1 ) ) == 150 );
static_assert( jkx::ThrowDeadlineJK3MP( 100, 0, jkx::ThrowHoldSP( 65 ) ) == 230 );
static_assert( jkx::ThrowDeadlineJK3MP( 229, 230, jkx::ThrowHoldSP( 250 ) ) == 230 );
static_assert( jkx::ThrowDeadlineJK3MP( 230, 230, jkx::ThrowHoldSP( 250 ) ) == 430 );
