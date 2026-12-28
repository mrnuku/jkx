// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/Rotation.h"

static_assert( !jkx::RefreshArenaMP( false, true, true, false ) );
static_assert( !jkx::RefreshArenaMP( true, false, false, false ) );
static_assert( jkx::RefreshArenaMP( true, true, false, false ) );
static_assert( jkx::RefreshArenaMP( true, false, true, false ) );
static_assert( !jkx::RefreshArenaMP( true, true, true, true ) );
static_assert( !jkx::EarlierArenaMP( 0, 0, -1 ) );
static_assert( !jkx::EarlierArenaMP( 0, -1, 2 ) );
static_assert( jkx::EarlierArenaMP( 8, 0, -1 ) );
static_assert( jkx::EarlierArenaMP( 8, 0, 4 ) );
static_assert( jkx::EarlierArenaMP( 8, 12, 0 ) );
static_assert( !jkx::EarlierArenaMP( 8, 0, 12 ) );
static_assert( jkx::EarlierArenaMP( 8, 10, 12 ) );
static_assert( !jkx::EarlierArenaMP( 8, 12, 10 ) );
static_assert( !jkx::SameArenaRuleMP( true, true, false ) );
static_assert( !jkx::SameArenaRuleMP( true, false, true ) );
static_assert( jkx::SameArenaRuleMP( true, true, true ) );
static_assert( jkx::SameArenaRuleMP( false, true, false ) );
