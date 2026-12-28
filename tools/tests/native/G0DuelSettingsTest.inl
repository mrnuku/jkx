// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/DuelSettings.h"

static_assert( jkx::DuelPingAllowedJK3MP( false, 998 ) );
static_assert( !jkx::DuelPingAllowedJK3MP( false, 999 ) );
static_assert( !jkx::DuelPingAllowedJK3MP( false, 1000 ) );
static_assert( jkx::DuelPingAllowedJK3MP( true, 999 ) );

static_assert( jkx::DuelVoteLimitJK3MP( true, false, true, 0 ) == 3 );
static_assert( jkx::DuelVoteLimitJK3MP( true, false, true, 2 ) == 2 );
static_assert( jkx::DuelVoteLimitJK3MP( true, false, true, 3 ) == 3 );
static_assert( jkx::DuelVoteLimitJK3MP( true, false, true, 4 ) == 3 );
static_assert( jkx::DuelVoteLimitJK3MP( true, true, false, 0 ) == 0 );
static_assert( jkx::DuelVoteLimitJK3MP( true, true, false, 19 ) == 20 );
static_assert( jkx::DuelVoteLimitJK3MP( true, true, false, 20 ) == 20 );
static_assert( jkx::DuelVoteLimitJK3MP( true, true, false, 21 ) == 21 );
static_assert( jkx::DuelVoteLimitJK3MP( true, true, true, 1 ) == 1 );
static_assert( jkx::DuelVoteLimitJK3MP( true, false, false, 10 ) == 10 );
static_assert( jkx::DuelVoteLimitJK3MP( false, false, true, 10 ) == 10 );
static_assert( jkx::DuelVoteLimitJK3MP( false, true, false, 1 ) == 1 );
