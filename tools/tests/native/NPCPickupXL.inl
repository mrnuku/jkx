// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Recovery.h"
#include "src/game/jkx/mp/Pickup.h"
#include "src/game/jkx/jk3mp/ForceRegen.h"

namespace {
static_assert( jkx::ItemPermissionJK3MP( 4, false ) && !jkx::ItemPermissionJK3MP( 2, false ) );
static_assert( jkx::ArenaArmorGain( true, 99, 100, jkx::arenaItems[ 1 ] ) == 100 );
static_assert( jkx::ArenaArmorGain( true, 100, 100, jkx::arenaItems[ 1 ] ) == 0 );
static_assert( jkx::TakeHoldableJK3MP( 11, 1 << 10 ) && !jkx::TakeHoldableJK3MP( 11, 1 << 11 ) );

constexpr bool NPCPowerupXL( ) {
	int boon = 0, ysalamiri = 0;
	if ( jkx::TakePowerupJK3MP( 12, 25, 1550, boon, ysalamiri ) ||
		 jkx::TakePowerupJK3MP( 13, 25, 1550, boon, ysalamiri ) ||
		 !jkx::TakePowerupJK3MP( 14, 25, 1550, boon, ysalamiri ) || boon != 26000 ||
		 !jkx::TakePowerupJK3MP( 14, 3, 1700, boon, ysalamiri ) || boon != 29000 ) {
		return false;
	}
	int regen = 1800, energy = 50;
	return jkx::RegenerateForceJK3MP( 1801, 200, false, jkx::ItemActiveJK3MP( boon, 1801 ), regen, energy ) == 6 &&
		   jkx::ForceBoonReserveMP( energy, 51 ) == 54 && jkx::TakePowerupJK3MP( 15, 2, 2010, boon, ysalamiri ) &&
		   !boon && ysalamiri == 4000 && jkx::TakePowerupJK3MP( 15, 1, 4000, boon, ysalamiri ) && ysalamiri == 5000 &&
		   !jkx::TakePowerupJK3MP( 14, 25, 5000, boon, ysalamiri ) &&
		   jkx::TakePowerupJK3MP( 14, 25, 5001, boon, ysalamiri ) && boon == 30000;
}

static_assert( NPCPowerupXL( ) );
}
