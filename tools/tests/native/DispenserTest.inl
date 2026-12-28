// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/Dispenser.h"

static_assert( jkx::WalkerSupplyGainJK3MP( 0, 800 ) == 0 );
static_assert( jkx::WalkerSupplyGainJK3MP( 600, 800 ) == 80 );
static_assert( jkx::WalkerSupplyGainJK3MP( 799, 800 ) == 1 );
static_assert( jkx::WalkerSupplyGainJK3MP( 800, 800 ) == 0 );
static_assert( jkx::WalkerSupplyGainJK3MP( 801, 800 ) == 0 );
#include "src/game/jkx/jk3mp/hud/LocalTimer.h"

static_assert( jkx::PlayerTouchesItemMP( -49, -36, 36, false ) );
static_assert( !jkx::PlayerTouchesItemMP( -50, 0, 0, false ) );
static_assert( jkx::PlayerTouchesItemMP( -50, -36, 36, false, true ) );
static_assert( !jkx::PlayerTouchesItemMP( -50.01f, 0, 0, false, true ) );
static_assert( !jkx::PlayerTouchesItemMP( 44.01f, 0, 0, false, true ) );
static_assert( !jkx::PlayerTouchesItemMP( -49.5f, 0, 0, false, false ) );
static_assert( jkx::PlayerTouchesItemMP( -50, 36, -36, true ) );
static_assert( !jkx::PlayerTouchesItemMP( -51, 0, 0, true ) );
static_assert( jkx::PlayerTouchesItemMP( 44, 36, 36, false ) );
static_assert( !jkx::PlayerTouchesItemMP( 45, 0, 0, true ) );
static_assert( !jkx::PlayerTouchesItemMP( 0, -37, 0, false ) );
static_assert( !jkx::PlayerTouchesItemMP( 0, 0, -37, true ) );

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
static_assert( jkx::TOSS_DEBOUNCE_TIME == 5000 && jkx::TOSSED_ITEM_STAY_PERIOD == 20000 );
static_assert( !jkx::TossReadyJK3MP( 4999, 5000, false, false, true ) );
static_assert( jkx::TossReadyJK3MP( 5000, 5000, false, false, true ) );
static_assert( !jkx::TossReadyJK3MP( 5000, 5000, true, false, true ) );
static_assert( !jkx::TossReadyJK3MP( 5000, 5000, false, true, true ) );
static_assert( !jkx::TossReadyJK3MP( 5000, 5000, false, false, false ) );
static_assert( !jkx::TouchSupplyJK3MP( true, 999, 0, 0, 0 ) );
static_assert( jkx::TouchSupplyJK3MP( true, 1000, -49, 36, -36 ) );
static_assert( !jkx::TouchSupplyJK3MP( true, 1000, -50, 36, -36 ) );
static_assert( jkx::TouchSupplyJK3MP( false, 0, 44, -36, 36 ) );
static_assert( !jkx::TouchSupplyJK3MP( false, 0, 45, 0, 0 ) );
static_assert( !jkx::TouchSupplyJK3MP( false, 0, 0, 0, 37 ) );
static_assert( jkx::AmmoAllGainJK3MP( 1, true, true, false, 480 ) == 100 );
static_assert( jkx::AmmoAllGainJK3MP( 3, true, false, false, 240 ) == 60 );
static_assert( jkx::AmmoAllGainJK3MP( 5, true, false, false, 350 ) == 0 );
static_assert( jkx::AmmoAllGainJK3MP( 8, true, true, false, 24 ) == 5 );
static_assert( jkx::AmmoAllGainJK3MP( 8, false, false, false, 0 ) == 2 );
static_assert( jkx::AmmoAllGainJK3MP( 9, true, false, false, 0 ) == 0 );
static_assert( jkx::AmmoAllGainJK3MP( 10, true, false, true, 9 ) == 1 );
static_assert( jkx::AmmoAllGainJK3MP( 11, true, true, true, 15 ) == 2 );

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
static_assert( Supply( 13, 1, 300, 2, 400 ) );
static_assert( Supply( 14, 5, 300, 40, 800 ) );
static_assert( Supply( 15, 0, 0, 0, 0 ) );
}

static_assert( jkx::LocalTimerHeight( 100, 5100, 5000, 1, 1 ) == 50 );
static_assert( jkx::LocalTimerHeight( 2600, 5100, 5000, 1, 1 ) == 25 );
static_assert( jkx::LocalTimerHeight( 5099, 5100, 5000, 1, 1 ) == 0.1f );
static_assert( jkx::LocalTimerHeight( 5100, 5100, 5000, 1, 1 ) == 0 );
static_assert( jkx::LocalTimerHeight( 99, 5100, 5000, 1, 1 ) == 0 );
static_assert( jkx::LocalTimerHeight( 100, 5100, 5000, 2, 1 ) == 0 );
static_assert( jkx::LocalTimerHeight( 100, 5100, 5000, 1, 2 ) == 0 );
