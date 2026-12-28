// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/SplitAnimation.h"

static_assert( jkx::MatchSplitSP( true, false, false, true, true, false, true ) );
static_assert( !jkx::MatchSplitSP( true, false, false, false, true, true, false ) );
static_assert( jkx::MatchSplitSP( true, true, false, false, true, true, false ) );
static_assert( !jkx::MatchSplitSP( true, true, false, true, true, true, true ) );
static_assert( !jkx::MatchSplitSP( true, true, false, false, true, false, true ) );
static_assert( !jkx::MatchSplitSP( true, true, false, false, false, true, true ) );
static_assert( !jkx::MatchSplitSP( true, true, true, false, true, true, true ) );
static_assert( !jkx::MatchSplitSP( true, false, true, false, true, true, true ) );
static_assert( !jkx::MatchSplitSP( false, true, false, false, true, true, true ) );
static_assert( !jkx::MatchSplitSP( false, false, false, false, true, true, true ) );
