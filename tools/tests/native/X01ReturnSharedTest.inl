// Copyright (C) 2026 JKX
// Signed Raven pickup counts must not collide with Q4's infinite sentinel.
static_assert( jkx::PickupBalance( 3, 0, -4, jkx::AmmoAfterPickupSP( 3, 10, -4, false ) ) == -1 );
static_assert( jkx::PickupBalance( 0, -1, -3, 0 ) == -4 );
static_assert( jkx::PickupBalance( 0, -4, 3, 3 ) == -1 );
static_assert( jkx::PickupBalance( 0, -4, 4, 4 ) == 0 );
static_assert( jkx::PickupBalance( 0, -4, 12, 10 ) == 8 );
static_assert( jkx::PickupBalance( 0, -4, 100, 10 ) == 10 );
static_assert( jkx::PickupBalance( -1, 0, 100, 10 ) == -1 );
static_assert( jkx::PickupBalance( 0, 0, 5, 0 ) == 0 );
static_assert( jkx::PickupBalance( 10, 0, -11, jkx::ArenaAmmoAfterPickup( true, 10, 10, -11, false ) ) == 10 );
static_assert( jkx::PickupBalance( 10, 0, -11, jkx::ArenaAmmoAfterPickup( false, 10, 10, -11, false ) ) == -1 );
static_assert( jkx::ArenaWeaponQuantity( 50, -20, false ) == 70 );
static_assert( jkx::ArenaWeaponQuantity( 50, -20, false, true ) == 50 );
static_assert( jkx::PickupBalance( 0, -2147483647, -50, 0 ) == -2147483647 - 1 );
