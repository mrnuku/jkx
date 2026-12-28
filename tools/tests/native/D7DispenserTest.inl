// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/Dispenser.h"

namespace dispenserFixture {
constexpr jkx::dispenserAmmo_t	   rifle = jkx::DispenserAmmoJK3MP( 1 );
constexpr jkx::dispenserTransfer_t both	 = jkx::DispenserTransferJK3MP( 148, 150, rifle, 299, 100, 0 );
static_assert( both.heal == 2 && both.refill == 1 && both.supplying && both.nextSupply == 450 );

// A new patient still gets health and the supply loop at the exact deadline.
constexpr jkx::dispenserTransfer_t waiting = jkx::DispenserTransferJK3MP( 10, 100, rifle, 0, 450, both.nextSupply );
static_assert( waiting.heal == 4 && waiting.refill == 0 && waiting.supplying && waiting.nextSupply == 450 );
constexpr jkx::dispenserTransfer_t ready = jkx::DispenserTransferJK3MP( 100, 100, rifle, 0, 451, waiting.nextSupply );
static_assert( ready.heal == 0 && ready.refill == 2 && ready.nextSupply == 801 );

constexpr jkx::dispenserTransfer_t pistol =
	jkx::DispenserTransferJK3MP( 100, 100, jkx::DispenserAmmoJK3MP( 0 ), 10, 500, 0 );
static_assert( pistol.supplying && pistol.refill == 0 && pistol.nextSupply == 1300 );
constexpr jkx::dispenserTransfer_t dead = jkx::DispenserTransferJK3MP( 0, 100, rifle, 0, 600, 0 );
static_assert( !dead.supplying && !dead.heal && !dead.refill && !dead.nextSupply );
static_assert( !jkx::DispenserTransferJK3MP( 110, 100, rifle, 300, 600, 0 ).supplying );
static_assert( !jkx::DispenserTransferJK3MP( 110, 100, rifle, 301, 600, 0 ).heal );
static_assert( !jkx::DispenserTransferJK3MP( 100, 100, rifle, -1, 600, 0 ).supplying );
}
