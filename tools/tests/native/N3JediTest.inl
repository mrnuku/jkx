// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ai/Jedi.h"

static_assert( jkx::JediJumpGoalJK3MP( false, false, false, false, 0 ) );
static_assert( !jkx::JediJumpGoalJK3MP( true, false, false, false, 0 ) );
static_assert( !jkx::JediJumpGoalJK3MP( true, true, true, false, 0 ) );
static_assert( !jkx::JediJumpGoalJK3MP( true, true, false, true, 1 ) );
static_assert( jkx::JediJumpGoalJK3MP( true, true, false, true, 0 ) );
