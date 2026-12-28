// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/vehicle/Volley.h"
#include "src/game/jkx/mp/RocketLock.h"

// A world hit does not freeze a live clock. A later empty ray freezes it,
// and intervening obstructions cannot restart it before reacquisition.
static_assert( !jkx::FreezeVehicleLockJK3MP( false, false, false ) );
static_assert( jkx::FreezeVehicleLockJK3MP( true, false, false ) );
static_assert( jkx::FreezeVehicleLockJK3MP( false, true, false ) );
static_assert( !jkx::FreezeVehicleLockJK3MP( false, true, true ) );
static_assert( !jkx::DropVehicleLockJK3MP( false, true, 600, 600 ) );
static_assert( jkx::DropVehicleLockJK3MP( false, true, 601, 600 ) );
static_assert( jkx::DropVehicleLockJK3MP( jkx::rocketLock_t::BreakLockJK3MP( true, 600, 600 ), false, 600, 600 ) );
// Eight wedges are visible before the ten required for guidance.
static_assert( jkx::rocketLock_t::VehicleWedges( 600, 1200 ) == 8 );
static_assert( !jkx::VehicleLockReadyJK3( 600, 1200 ) );
static_assert( jkx::VehicleLockReadyJK3( 750, 1200 ) );
// A cooling bank and an unrelated primary shot preserve the target on release.
static_assert( !jkx::ConsumeVehicleLockJK3MP( true, 0 ) );
static_assert( !jkx::ConsumeVehicleLockJK3MP( false, 1 ) );
static_assert( jkx::ConsumeVehicleLockJK3MP( true, 2 ) );
static_assert( jkx::VehicleLockBankJK3MP( -1, 2 ) == 0 );
static_assert( jkx::VehicleLockBankJK3MP( 42, 2 ) == 2 );
static_assert( jkx::VehicleLockBankJK3MP( 42, 0 ) == 1 );
static_assert( jkx::VehicleLockBankJK3MP( 42, 1 ) == 1 );
