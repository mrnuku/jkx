// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/TurretLaunch.h"

static_assert( jkx::TurretLaunchMP( true, false ).snapOrigin );
static_assert( jkx::TurretLaunchMP( true, false ).fuse == 10 );
static_assert( jkx::TurretLaunchMP( true, false ).bounces == 8 );
static_assert( jkx::TurretLaunchMP( false, true ).snapOrigin );
static_assert( jkx::TurretLaunchMP( false, true ).fuse == 5 );
static_assert( jkx::TurretLaunchMP( false, true ).bounces == 8 );
static_assert( !jkx::TurretLaunchMP( false, false ).snapOrigin );
static_assert( jkx::TurretLaunchMP( false, false ).fuse == 10 );
static_assert( jkx::TurretLaunchMP( false, false ).bounces == 0 );
