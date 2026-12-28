// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Behavior.h"
#include "src/game/jkx/ai/EnemySearch.h"

static_assert( jkx::OrderFireReadyJK3MP( true, 100, 100, 100, 100 ) );
static_assert( !jkx::OrderFireReadyJK3MP( false, 100, 0, 0, 0 ) );
static_assert( !jkx::OrderFireReadyJK3MP( true, 100, 101, 100, 100 ) );
static_assert( !jkx::OrderFireReadyJK3MP( true, 100, 100, 101, 100 ) );
static_assert( !jkx::OrderFireReadyJK3MP( true, 100, 100, 100, 101 ) );
static_assert( !jkx::SearchForReplacement( false, 1024 * 1024, 1024 ) );
static_assert( jkx::SearchForReplacement( false, 1024 * 1024 + 1, 1024 ) );
static_assert( !jkx::SearchForReplacement( true, 1024 * 1024 + 1, 1024 ) );
