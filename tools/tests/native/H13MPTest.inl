// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/TurretAim.h"

static_assert( jkx::CreepToPositionMP( 180, 0 ) == 90 );
static_assert( jkx::CreepToPositionMP( 180, 90 ) == 180 );
static_assert( jkx::CreepToPositionMP( 42.5f, 90 ) == 42.5f );
static_assert( jkx::CreepToPositionMP( 10, 350 ) == 79 );
static_assert( jkx::CreepToPositionMP( 350, 10 ) == 281 );
static_assert( jkx::CreepToPositionMP( 180.5f, 0 ) == 90 );
static_assert( jkx::CreepToPositionMP( 360.5f, 360 ) == 360.5f );
static_assert( jkx::CreepToPositionMP( 360.5f, 359 ) == -0.5f );
static_assert( jkx::TurretIdleTurnMP( 200, 0 ) == 0 );
static_assert( jkx::TurretIdleTurnMP( 300, 200 ) == 3 );
static_assert( jkx::TurretIdleTurnMP( 14400, 200 ) == 360 );
static_assert( jkx::TurretIdleYawMP( 360 ) == 360 );
static_assert( jkx::TurretIdleYawMP( jkx::CreepToPositionMP( 360.5f, 360 ) ) == -0.5f );
static_assert( jkx::CreepToPositionMP( -0.5f + jkx::TurretIdleTurnMP( 300, 200 ), -0.5f ) == 2.5f );
#include "src/game/jkx/mp/Armor.h"
#include "src/game/jkx/mp/ShieldHit.h"

// G_Damage uses the absorbed amount, not the discounted charge cost.
static_assert( jkx::CheckArmorMP( 27, 50, false, true ).shieldSpent == 13 );
static_assert( jkx::ShieldDurationMP( 27 - jkx::CheckArmorMP( 27, 50, false, true ).healthDamage ) == 905 );
static_assert( jkx::ShieldDurationMP( 27 - jkx::CheckArmorMP( 27, 50, true, true ).healthDamage ) == 710 );
