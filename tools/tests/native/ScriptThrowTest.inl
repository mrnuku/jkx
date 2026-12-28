// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/ThrowActor.h"

// Both campaigns require 15 to start. Debit only after collecting receivers.
static_assert( jkx::THROW_BASE_COST_SP == 15 );
static_assert( jkx::ThrowCostSP( true, 1, 0 ) == 5 && jkx::ThrowCostSP( false, 3, 0 ) == 5 );
static_assert( jkx::ThrowCostSP( true, 2, 4 ) == 15 && jkx::ThrowCostSP( false, 1, 3 ) == 15 );
static_assert( jkx::ThrowCostSP( false, 2, 1 ) == 15 && jkx::ThrowCostSP( false, 2, 2 ) == 20 );
static_assert( jkx::ThrowCostSP( false, 2, 6 ) == 50 && jkx::ThrowCostSP( true, 3, 2 ) == 30 );
static_assert( jkx::ThrowCostSP( true, 3, 3 ) == 45 && jkx::ThrowCostSP( false, 3, 4 ) == 50 );
