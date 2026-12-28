// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Pickup.h"
#include "src/game/jkx/jk3mp/hud/Inventory.h"

static_assert( !jkx::PickupNoticeMP( true, 4 ) && !jkx::PickupNoticeMP( true, 5 ) );
static_assert( jkx::PickupNoticeMP( true, 6 ) && jkx::PickupNoticeMP( false, 4 ) );
static_assert( jkx::InventorySideJK3MP( 1, 0, 0, true ) == 0 );
static_assert( jkx::InventorySideJK3MP( 4, 0, 0, true ) == 2 );
static_assert( jkx::InventorySideJK3MP( 4, 0, 0, false ) == 1 );
// Sentry selected in a full inventory. Jetpack and dispensers consume all three
// right slots while the left retains the medical packs and binoculars.
static_assert( jkx::InventorySideJK3MP( 11, 5, 0x1c0, true ) == 0 );
static_assert( jkx::InventorySideJK3MP( 11, 5, 0x1c0, false ) == 3 );
static_assert( jkx::InventorySideJK3MP( 11, 0, 0x1c0, false ) == 2 );
