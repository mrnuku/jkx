// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/vehicle/EmplacedPolicy.h"

// Mounted users have a snapshot owner and a life, but no pilot movement state.
static_assert( jkx::MountedUserMP( 1, 4, 4, 1, false, false, true ) );
static_assert( !jkx::MountedUserMP( 0, 4, 4, 1, false, false, true ) );
static_assert( !jkx::MountedUserMP( 1, 4, 5, 1, false, false, true ) );
static_assert( !jkx::MountedUserMP( 1, 4, 4, 0, false, false, true ) );
static_assert( !jkx::MountedUserMP( 1, 4, 4, 1, true, false, true ) );
static_assert( !jkx::MountedUserMP( 1, 4, 4, 1, false, true, true ) );
static_assert( !jkx::MountedUserMP( 1, 4, 4, 1, false, false, false ) );
