// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/DeathDrops.h"
#include "../../../src/game/jkx/mp/ForcePowers.h"

// A moving rank-three defender still resists at rank two. Charging
// prevents that counter in Academy only, even against a level-one pull.
static_assert( jkx::CanCounterThrowMP( false, true, true, false, true, 180 ) );
static_assert( !jkx::CanCounterThrowMP( true, true, true, false, true, 0 ) );
static_assert( !jkx::CanCounterThrowMP( false, false, false, false, false, 0 ) );
static_assert( !jkx::CanCounterThrowMP( true, false, false, false, true, 0 ) );
static_assert( !jkx::CanPullWeapon( 1, jkx::ThrowDefense( 3, true ), 64, 1 ) );
static_assert( jkx::CanPullWeapon( 1, 0, 64, 1 ) );

// The Siege test uses yaw only and keeps both boundary angles inclusive.
static_assert( jkx::CanCounterThrowMP( true, true, false, true, true, -60 ) );
static_assert( jkx::CanCounterThrowMP( true, true, false, true, true, 60 ) );
static_assert( !jkx::CanCounterThrowMP( true, true, false, true, true, 60.1f ) );
static_assert( !jkx::CanCounterThrowMP( true, true, false, true, true, -60.1f ) );
static_assert( jkx::CanCounterThrowMP( true, true, false, true, false, 180 ) );
static_assert( jkx::CanCounterThrowMP( true, true, false, false, true, 180 ) );
static_assert( jkx::ThrowDuration( true, true ) == 200 && jkx::ThrowDuration( true ) == 400 );

// The extra Academy weapons participate only in that title's drops.
static_assert( jkx::TossCount( 14, 80, false, true ) == 50 && jkx::RemoveOnToss( 14, 30, true ) );
static_assert( jkx::TossCount( 13, 30, false, true ) == 30 && jkx::RemoveOnToss( 13, 0, true ) );
static_assert( !jkx::TossCount( 14, 80, false ) && !jkx::TossCount( 13, 30, true, true ) );
static_assert( jkx::CanGrabDroppedWeapon( true, 14, 300, 300 ) );
