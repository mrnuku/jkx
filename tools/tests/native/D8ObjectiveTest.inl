// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/Objective.h"

static_assert( jkx::NoticeActivatorMP( jkx::ObjectiveNoticeMP( 16, -1 ) ) == -1 );
static_assert( jkx::NoticeObjectiveMP( jkx::ObjectiveNoticeMP( 16, 0 ) ) == 16 );
static_assert( jkx::NoticeActivatorMP( jkx::ObjectiveNoticeMP( 1, 0 ) ) == 0 );
static_assert( jkx::NoticeObjectiveMP( jkx::ObjectiveNoticeMP( 0, 31 ) ) == 0 );
static_assert( jkx::NoticeActivatorMP( jkx::ObjectiveNoticeMP( 16, 63 ) ) == 63 );
static_assert( jkx::ObjectiveActivatorMP( true, false, 5 ) == -1 );
static_assert( jkx::ObjectiveActivatorMP( true, true, 5 ) == 5 );
static_assert( jkx::ObjectiveActivatorMP( false, false, 5 ) == 5 );
