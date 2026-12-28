// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/vehicle/EmplacedPolicy.h"

static_assert( jkx::MountedCommandMP( true, false, false ) );
static_assert( !jkx::MountedCommandMP( false, false, false ) );
static_assert( !jkx::MountedCommandMP( true, true, false ) );
static_assert( !jkx::MountedCommandMP( true, false, true ) );
