// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/RemotePose.h"

static_assert( jkx::RemoteResetFrameMP( 0, false ) == -1 );
static_assert( jkx::RemoteResetFrameMP( 124, false ) < 124 );
static_assert( jkx::RemoteResetFrameMP( 124, true ) == 124 );

static_assert( jkx::RemotePoseFractionMP( 20, 60, -10 ) == 0.0f );
static_assert( jkx::RemotePoseFractionMP( 20, 60, 10 ) == 0.25f );
static_assert( jkx::RemotePoseFractionMP( 20, 60, 50 ) == 1.0f );
static_assert( jkx::RemotePoseFractionMP( 60, 60, 0 ) == 1.0f );
static_assert( jkx::RemoteBobMP( 248, 8, 0.25f ) == 252 );
static_assert( jkx::RemoteBobMP( 248, 8, 0.5f ) == 0 );
static_assert( jkx::RemoteBobMP( 248, 8, 1.0f ) == 8 );
static_assert( !jkx::RemotePoseCutMP( false, false, false, 32, 4096.0f, false ) );
static_assert( jkx::RemotePoseCutMP( true, false, false, 32, 0.0f, false ) );
static_assert( jkx::RemotePoseCutMP( false, true, false, 32, 0.0f, false ) );
static_assert( jkx::RemotePoseCutMP( false, false, true, 32, 0.0f, false ) );
static_assert( jkx::RemotePoseCutMP( false, false, false, 0, 0.0f, false ) );
static_assert( jkx::RemotePoseCutMP( false, false, false, 32, 4097.0f, false ) );
static_assert( jkx::RemotePoseCutMP( false, false, false, 32, 1.0f, true ) );
