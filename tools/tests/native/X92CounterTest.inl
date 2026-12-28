// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/force/Counter.h"

static_assert( jkx::BlockedPushSoundSP( false, false, true, 1, 2999, 3000 ) );
static_assert( !jkx::BlockedPushSoundSP( true, false, true, 1, 2999, 3000 ) );
static_assert( jkx::BlockedPushSoundSP( true, true, true, 1, 2999, 3000 ) );
static_assert( jkx::BlockedPushSoundSP( true, false, false, 1, 2999, 3000 ) );
static_assert( !jkx::BlockedPushSoundSP( true, true, false, 1, 3000, 3000 ) );
static_assert( !jkx::BlockedPushSoundSP( false, true, false, 0, 2999, 3000 ) );
