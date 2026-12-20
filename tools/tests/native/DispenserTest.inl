#include "src/game/jkx/jk3mp/Dispenser.h"

static_assert( jkx::HasDispenserJK3MP( 1 << 8 ) );
static_assert( jkx::HasDispenserJK3MP( 1 << 9 ) );
static_assert( !jkx::HasDispenserJK3MP( ( 1 << 7 ) | ( 1 << 10 ) ) );
static_assert( jkx::RepairableJK3MP( true, 0, 1, 100 ) );
static_assert( !jkx::RepairableJK3MP( false, 1, 10, 100 ) );
static_assert( !jkx::RepairableJK3MP( true, -1, 10, 100 ) );
static_assert( !jkx::RepairableJK3MP( true, 1, 0, 100 ) );
static_assert( !jkx::RepairableJK3MP( true, 1, 100, 100 ) );
static_assert( jkx::SupplyAmountJK3MP( 94, 100, 10 ) == 6 );
static_assert( jkx::SupplyAmountJK3MP( 90, 100, 4 ) == 4 );
static_assert( jkx::SupplyAmountJK3MP( 99, 100, 4 ) == 1 );
static_assert( jkx::SupplyAmountJK3MP( 320, 300, 10 ) == 0 );
static_assert( jkx::SupplyAmountJK3MP( -1, 300, 10 ) == 0 );
static_assert( jkx::DispenserLoopJK3MP( 499, 500, 600 ) == 1 );
static_assert( jkx::DispenserLoopJK3MP( 500, 500, 600 ) == 2 );
static_assert( jkx::DispenserLoopJK3MP( 600, 500, 600 ) == 0 );

namespace dispenserFixture {
constexpr bool Supply( int slot, int reserve, int maximum, int cost, int interval ) {
	const jkx::dispenserAmmo_t ammo = jkx::DispenserAmmoJK3MP( slot );
	return ammo.slot == reserve && ammo.maximum == maximum && ammo.cost == cost && ammo.interval == interval;
}

static_assert( Supply( -1, 0, 0, 0, 0 ) );
static_assert( Supply( 0, 1, 300, 0, 800 ) );
static_assert( Supply( 1, 1, 300, 2, 350 ) );
static_assert( Supply( 2, 0, 0, 0, 0 ) );
static_assert( Supply( 3, 3, 300, 5, 600 ) );
static_assert( Supply( 4, 4, 300, 5, 1000 ) );
static_assert( Supply( 5, 5, 300, 1, 100 ) );
static_assert( Supply( 6, 6, 300, 8, 500 ) );
static_assert( Supply( 7, 7, 300, 10, 700 ) );
static_assert( Supply( 8, 8, 25, 1, 900 ) );
static_assert( Supply( 9, 9, 10, 1, 800 ) );
static_assert( Supply( 10, 10, 10, 1, 800 ) );
static_assert( Supply( 11, 11, 10, 1, 800 ) );
static_assert( Supply( 12, 0, 0, 0, 0 ) );
}
