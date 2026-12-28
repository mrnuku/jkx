// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/TriggerPolicy.h"

static_assert( jkx::VISIBLE_CHECK_MSEC == 200 );
static_assert( !jkx::WithinTriggerDistance( 0, 0 ) );
static_assert( !jkx::WithinTriggerDistance( 64, 64 ) );
static_assert( jkx::WithinTriggerDistance( 63.5f, 64 ) );
static_assert( !jkx::VisibleTriggerRequiresSight( jkx::GAME_JK2, 2 ) );
static_assert( jkx::VisibleTriggerRequiresSight( jkx::GAME_JK3, 3 ) );
static_assert( !jkx::VisibleTriggerRequiresSight( jkx::GAME_JK3, 129 ) );
static_assert( !jkx::InTriggerView( 512, 0, 1, 0 ) );
static_assert( !jkx::InTriggerView( 511, -1, 0.7f, -1 ) );
static_assert( jkx::InTriggerView( 511, 0, 0.71f, 0 ) );
static_assert( !jkx::InTriggerView( 500, 600, 0.5f, 45 ) );
static_assert( jkx::InTriggerView( 599, 600, 0.51f, 45 ) );
static_assert( !jkx::InTriggerView( 600, 600, 1, 45 ) );
