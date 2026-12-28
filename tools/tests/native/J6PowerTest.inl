// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ai/JediPower.h"
#include "../../../src/game/jkx/mp/Drain.h"

static_assert( jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Drain, 2, 20, 20, 0 ) );
static_assert( jkx::DrainActionMP( 2, true, false, 1, 20, 0, 0, 0 ) == jkx::drainActionMP_t::Idle );
static_assert( !jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Grip, 3, 59, 0, 0 ) );
static_assert( jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Grip, 2, 30, 0, 0 ) );
static_assert( !jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Grip, 0, 100, 1, 0 ) );
static_assert( !jkx::JediPowerReserveJK3MP( jkx::forceLoadout_t::Pull, 1, 100, 0, 1 << jkx::forceLoadout_t::Pull ) );
static_assert( !jkx::JediContinueGripJK3MP( 3, true, 99, 100, 256, 1, false ) );
static_assert( !jkx::JediContinueGripJK3MP( 3, false, 99, 100, 256, 1, true ) );
static_assert( jkx::JediContinueGripJK3MP( 3, true, 100, 100, 256, -1, true ) );
static_assert( !jkx::JediContinueGripJK3MP( 3, true, 101, 100, 256, 1, true ) );

// Knowing Seeing does not activate it. Speed uses an independent roll,
// and reaching the dodge can still fail ForceSpeed's 500-point override.
static_assert( !jkx::JediRifleDodgeJK3MP( 1, true, false, false, 3, false, 3, 100 ) );
static_assert( !jkx::JediRifleDodgeJK3MP( 1, true, false, true, 2, false, 3, 100 ) );
static_assert( jkx::JediRifleDodgeJK3MP( 1, true, false, true, 3, true, 0, 0 ) );
static_assert( jkx::JediRifleDodgeJK3MP( 1, true, false, true, 5, false, 0, 0 ) );
static_assert( !jkx::JediRifleDodgeJK3MP( 2, true, false, true, 3, false, 3, 100 ) );
static_assert( !jkx::JediRifleDodgeJK3MP( 2, true, false, false, 3, true, 3, 100 ) );
static_assert( !jkx::JediRifleDodgeJK3MP( 2, false, false, false, 0, false, 3, 100 ) );
static_assert( !jkx::JediRifleDodgeJK3MP( 2, true, true, false, 0, false, 3, 100 ) );
static_assert( !jkx::JediRifleDodgeJK3MP( 2, true, false, false, 0, false, 3, 49 ) );
static_assert( jkx::JediRifleDodgeJK3MP( 2, true, false, false, 0, false, 3, 50 ) );
static_assert( jkx::JediDodgeRollJK3MP( 3, 3 ) );
static_assert( !jkx::JediDodgeRollJK3MP( 3, 4 ) );
static_assert( jkx::JediDodgeRollJK3MP( 5, 5 ) );
static_assert( !jkx::JediDodgeRollJK3MP( 5, 7 ) );
