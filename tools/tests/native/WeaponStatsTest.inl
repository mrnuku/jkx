// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/WeaponStats.h"

static_assert( jkx::WeaponDamageScoreSP( 2147483647, 2147483647, 2147483647 ) == 429496730 );
static_assert( jkx::WeaponDamageScoreSP( 0, 100, 25 ) == 0 );
static_assert( jkx::WeaponDamageScoreSP( 1, 200, 9 ) == 1 );
static_assert( jkx::WeaponDamageScoreSP( 1, 200, 10 ) == 2 );
static_assert( jkx::WeaponDamageScoreSP( 100, 0, 21 ) == 3 );
// A boosted DEMP hit on a turret scores only its remaining health.
static_assert( jkx::WeaponDamageScoreSP( 11, 6 * 15, 0 ) == 2 );
static_assert( jkx::WeaponDamageScoreSP( -79, 6 * 15, 0 ) == 0 );
static_assert( jkx::KeepMissionStatsSP( true, false ) );
static_assert( !jkx::KeepMissionStatsSP( false, false ) );
static_assert( !jkx::KeepMissionStatsSP( true, true ) );

constexpr bool TestWeaponUseTimeSP( ) {
	int residual = 0;
	return jkx::WeaponUseTimeSP( residual, 999 ) == 0 && jkx::WeaponUseTimeSP( residual, 1 ) == 1 &&
		   jkx::WeaponUseTimeSP( residual, 2050 ) == 2 && residual == 50;
}
static_assert( TestWeaponUseTimeSP( ) );
