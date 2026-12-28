// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/common/weapon/MissileBounce.h"

static_assert( jkx::ShrapnelBounces( false, 0 ) == 2 && jkx::ShrapnelBounces( false, 1 ) == 3 );
static_assert( jkx::ShrapnelBounces( true, 0 ) == 5 && jkx::ShrapnelBounces( true, 3 ) == 8 );
static_assert( jkx::MissileDamping( true, false, true ) == 0.25f );
static_assert( jkx::MissileDamping( false, true, false ) == 1.0f );
static_assert( jkx::MissileDamping( false, false, true ) == 0.65f );
static_assert( jkx::MissileDamping( false, false, false ) == 0.5f );
static_assert( !jkx::MissileStops( false, true, true, 1, 0, 0 ) );
static_assert( jkx::MissileStops( true, false, true, 0.71f, 39, 2000 ) );
static_assert( !jkx::MissileStops( true, false, false, 0.7f, 0, 0 ) );
static_assert( !jkx::MissileStops( false, false, false, 1, 40, 1600 ) );
static_assert( !jkx::MissileStops( false, false, true, 1, 20, 1600 ) );
static_assert( jkx::MissileStops( false, false, true, 0.21f, 20, 1599 ) );
