// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/hud/Result.h"

static_assert( jkx::failureHeadingJK2.y == 230 && jkx::failureHeadingJK2.scale == 1.2f &&
			   !jkx::failureHeadingJK2.smallFont );
static_assert( jkx::failureReasonJK2.y == jkx::failureHeadingJK2.y + 30 &&
			   jkx::failureReasonJK2.scale == jkx::failureHeadingJK2.scale && !jkx::failureReasonJK2.smallFont );
static_assert( jkx::failureReloadJK2.y == 450 && jkx::failureReloadJK2.scale == 1 && jkx::failureReloadJK2.smallFont );

// A pending reason alone does not force failure. A blocked forced result
// is still eligible when the camera or pause releases before the deadline.
static_assert( !jkx::ShowResultSP( 3000, 2000, false, false, false, false ) );
static_assert( !jkx::ShowResultSP( 1500, 2000, true, true, false, true ) );
static_assert( jkx::ShowResultSP( 1501, 2000, true, true, false, false ) );

static_assert( jkx::FailureRowsJK3( false ) == 3 && jkx::FailureRowsJK3( true ) == 4 );
static_assert( jkx::FailureRowYJK3( 0 ) == 380 && jkx::FailureRowYJK3( 1 ) == 400 );
static_assert( jkx::FailureRowYJK3( 2 ) == 420 && jkx::FailureRowYJK3( 3 ) == 440 );
