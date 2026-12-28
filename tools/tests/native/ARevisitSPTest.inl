// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/vehicle/EmplacedPolicy.h"
#include "src/game/jkx/weapon/ArsenalPickupPolicy.h"

// Loose AMMO_EMPLACED follows the ordinary ammo cap. Mounting, unlike
// Touch_Item, may add the chair's count even at a full reserve.
static_assert( jkx::AmmoAfterPickupSP( 0, 999, jkx::PickupQuantitySP( true, false, 100, 0 ), false ) == 100 );
static_assert( jkx::EmplacedAmmo( jkx::AmmoAfterPickupSP( 750, 999, 100, false ), 200 ) == 999 );
static_assert( jkx::AmmoAfterPickupSP( 950, 999, 100, false ) == 999 );
static_assert( jkx::AmmoAfterPickupSP( 999, 999, 100, false ) == -1 );
static_assert( jkx::AmmoAfterPickupSP( 1, 50, jkx::PickupQuantitySP( true, false, 100, -5 ), false ) == 0 );
static_assert( jkx::AmmoAfterPickupSP( 0, 0, 100, false ) == -1 );
