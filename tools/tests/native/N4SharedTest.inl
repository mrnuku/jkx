// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/EnemySearch.h"

static_assert( !jkx::HiddenFromSearchSP( 0, 100, false, 1 ) );
static_assert( !jkx::HiddenFromSearchSP( 10, 100, false, 0 ) );
static_assert( jkx::HiddenFromSearchSP( 10, 101, false, 0 ) );
static_assert( !jkx::HiddenFromSearchSP( 10, 101, true, 0.5f ) );
static_assert( jkx::HiddenFromSearchSP( 10, 101, true, 0.51f ) );
static_assert( !jkx::SearchForReplacement( true, 1025 * 1025, 1024 ) );
static_assert( !jkx::SearchForReplacement( false, 1024 * 1024, 1024 ) );
static_assert( jkx::SearchForReplacement( false, 1025 * 1025, 1024 ) );
static_assert( !jkx::SearchLastWaypointSP( false, true, 0 ) );
static_assert( !jkx::SearchLastWaypointSP( true, false, 0 ) );
static_assert( !jkx::SearchLastWaypointSP( true, true, -1 ) );
static_assert( jkx::SearchLastWaypointSP( true, true, 0 ) );
static_assert( !jkx::ClearOnFailedSearchSP( false, false ) );
static_assert( jkx::ClearOnFailedSearchSP( true, false ) );
static_assert( jkx::ClearOnFailedSearchSP( false, true ) );
