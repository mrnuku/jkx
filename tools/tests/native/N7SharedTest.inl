// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/ai/Follow.h"

static_assert( jkx::WaitForNavGoalSP( false, false ) );
static_assert( jkx::WaitForNavGoalSP( false, true ) );
static_assert( !jkx::WaitForNavGoalSP( true, false ) );
static_assert( jkx::WaitForNavGoalSP( true, true ) );
static_assert( !jkx::RetryJumpSP( false, true, false ) );
static_assert( jkx::RetryJumpSP( true, true, false ) );
static_assert( !jkx::RetryJumpSP( true, true, true ) );
static_assert( !jkx::RetryJumpSP( true, false, false ) );
