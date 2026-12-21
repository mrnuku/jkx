#include "../../../src/game/jkx/sp/WeaponSelection.h"

static_assert( !jkx::WeaponChangeReadySP( 999, 1000, false ) );
static_assert( jkx::WeaponChangeReadySP( 1000, 1000, false ) );
static_assert( jkx::WeaponChangeReadySP( 999, 0, false ) );
static_assert( jkx::WeaponChangeReadySP( 999, 1000, true ) );
static_assert( jkx::CycleRiderWeaponJK3( 0, true ) == 1 && jkx::CycleRiderWeaponJK3( 1, true ) == 3 );
static_assert( jkx::CycleRiderWeaponJK3( 3, true ) == 0 && jkx::CycleRiderWeaponJK3( 0, false ) == 3 );
static_assert( jkx::CycleRiderWeaponJK3( 3, false ) == 1 && jkx::CycleRiderWeaponJK3( 1, false ) == 0 );
static_assert( !jkx::HolsterRiderWeaponJK3( 1, false, false, false, 500 ) );
static_assert( jkx::HolsterRiderWeaponJK3( 1, true, false, false, 501 ) );
static_assert( jkx::HolsterRiderWeaponJK3( 1, true, true, true, 501 ) );
static_assert( jkx::HolsterRiderWeaponJK3( 3, false, true, true, 501 ) );
static_assert( !jkx::HolsterRiderWeaponJK3( 3, true, true, true, 501 ) );
static_assert( jkx::RiderAimSideJK3( 0, 0.5f ) == 0 && jkx::RiderAimSideJK3( 0, -0.51f ) == -1 );
static_assert( jkx::RiderAimSideJK3( 1, -0.9f ) == 1 && jkx::RiderAimSideJK3( -1, 0.9f ) == -1 );
