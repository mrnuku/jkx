// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ai/BotPriority.h"
static_assert( jkx::BotPushProjectileMP( true, false, 256 * 256, 3 ) );
static_assert( !jkx::BotPushProjectileMP( true, false, 256 * 256, 2 ) );
static_assert( !jkx::BotPushProjectileMP( true, true, 1, 5 ) );
static_assert( !jkx::BotPushProjectileMP( false, false, 1, 5 ) );
static_assert( jkx::BotSeekMasterMP( true, false, false, false ) );
static_assert( !jkx::BotSeekMasterMP( true, true, false, false ) );
static_assert( !jkx::BotSeekMasterMP( true, false, true, false ) );
static_assert( !jkx::BotSeekMasterMP( true, false, false, true ) );
static_assert( jkx::BotCloseOnSaberMP( true, 255 * 255 ) );
static_assert( !jkx::BotCloseOnSaberMP( true, 256 * 256 ) );
static_assert( !jkx::BotCloseOnSaberMP( false, 1 ) );
static_assert( jkx::BotChallengeMP( true, true, true, 399, 50, -50 ) );
static_assert( !jkx::BotChallengeMP( false, true, true, 399, 0, 0 ) );
static_assert( !jkx::BotChallengeMP( true, false, true, 399, 0, 0 ) );
static_assert( !jkx::BotChallengeMP( true, true, true, 400, 0, 0 ) );
static_assert( !jkx::BotChallengeMP( true, true, true, 399, 51, 0 ) );
