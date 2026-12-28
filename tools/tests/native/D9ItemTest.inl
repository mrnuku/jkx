// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/SiegeItemPolicy.h"

static_assert( jkx::SiegePickup( 1, false, false, 1, 2, true ) );
static_assert( !jkx::SiegePickup( 0, false, false, 1, 2, true ) );
static_assert( !jkx::SiegePickup( 1, true, false, 1, 2, true ) );
static_assert( !jkx::SiegePickup( 1, false, true, 1, 2, true ) );
static_assert( !jkx::SiegePickup( 1, false, false, 2, 2, true ) );
static_assert( !jkx::SiegePickup( 1, false, false, 1, 2, false ) );
static_assert( jkx::SiegeDelivery( true, 1, 2, true ) );
static_assert( !jkx::SiegeDelivery( true, 1, 1, true ) );
static_assert( !jkx::SiegeDelivery( false, 1, 2, true ) );
static_assert( !jkx::SiegeDelivery( true, 1, 2, false ) );
static_assert( !jkx::SiegePickupTarget( true, true ) );
static_assert( jkx::SiegePickupTarget( false, true ) );
static_assert( jkx::SiegeItemCharge( 0, 100, 10, 10, 11 ) == 0 );
static_assert( jkx::SiegeItemCharge( 97, 100, 10, 10, 10 ) == 97 );
static_assert( jkx::SiegeItemCharge( 97, 100, 10, 10, 11 ) == 100 );
static_assert( !jkx::SiegeReturnDue( 0, 25000 ) );
static_assert( !jkx::SiegeReturnDue( 24000, 24000 ) );
static_assert( jkx::SiegeReturnDue( 24000, 24001 ) );
