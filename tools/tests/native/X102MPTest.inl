// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ai/TurretMPPolicy.h"
#include "../../../src/game/jkx/mp/vehicle/EmplacedPolicy.h"

// Hoth's preference requires an existing victim. It does not lock the walker in.
static_assert( !jkx::HothCandidateMP( 101, 100, true, false, false ) );
static_assert( jkx::HothCandidateMP( 101, 100, true, true, false ) );
static_assert( !jkx::HothCandidateMP( 101, 100, true, true, true ) );
static_assert( jkx::HothCandidateMP( 99, 100, false, true, true ) );
static_assert( !jkx::HothCandidateMP( 100, 100, false, true, false ) );
static_assert( jkx::TurretAimHeightMP( 272, 24 ) == 148 );
static_assert( jkx::TurretAimHeightMP( 40, 0 ) == 20 );
static_assert( jkx::TurretClientEyeMP( false ) == 36 );
static_assert( jkx::TurretClientEyeMP( true ) == 12 );
static_assert( jkx::TurretRescanMP( 125, true ) == 3125 );
static_assert( jkx::TurretRescanMP( 125, false ) == 625 );
static_assert( jkx::EmplacedWeaponBlockedMP( false, 1 ) );
static_assert( jkx::EmplacedWeaponBlockedMP( true, 0 ) );
static_assert( !jkx::EmplacedWeaponBlockedMP( false, 0 ) );
