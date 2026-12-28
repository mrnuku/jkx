// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/Rotation.h"

static_assert( !jkx::VoteRotationMP( false, false, false ) );
static_assert( jkx::VoteRotationMP( true, false, false ) );
static_assert( jkx::VoteRotationMP( false, true, false ) );
static_assert( jkx::VoteRotationMP( false, false, true ) );
static_assert( !jkx::DuelChangeMP( false, false, false, true ) );
static_assert( jkx::DuelChangeMP( true, false, true, true ) );
static_assert( !jkx::DuelChangeMP( true, true, true, true ) );
static_assert( jkx::DuelChangeMP( true, true, false, true ) );
static_assert( jkx::DuelChangeMP( true, true, true, false ) );
static_assert( jkx::RestartSecondsMP( false, false, 0 ) == 0 );
static_assert( jkx::RestartSecondsMP( true, false, 0 ) == 5 );
static_assert( jkx::RestartSecondsMP( true, true, 0 ) == 0 );
static_assert( jkx::RestartSecondsMP( true, true, -1 ) == 0 );
static_assert( jkx::RestartSecondsMP( true, true, 62 ) == 60 );
static_assert( jkx::RestartSecondsMP( false, true, 62 ) == 62 );
