// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Disconnect.h"

static_assert( !jkx::DisconnectWarningMP( 356, 100, 256, false ) );
static_assert( jkx::DisconnectWarningMP( 357, 100, 256, false ) );
static_assert( jkx::DisconnectWarningMP( 165, 100, 64, false ) );
static_assert( jkx::DisconnectWarningMP( 100, 100, 256, true ) );
static_assert( !jkx::DisconnectWarningMP( 500, -1, 256, true ) );
static_assert( !jkx::DisconnectWarningMP( 50, 100, 256, true ) );
static_assert( jkx::DisconnectIconMP( 511 ) && !jkx::DisconnectIconMP( 512 ) && jkx::DisconnectIconMP( 1024 ) );
