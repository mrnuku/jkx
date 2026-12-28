// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/weapon/LastCharge.h"

static_assert( !jkx::CanStartChargeSP( 0 ) );
static_assert( jkx::CanStartChargeSP( 1 ) );
static_assert( jkx::LastChargeCostSP( 1, 3 ) == 1 );
static_assert( jkx::LastChargeCostSP( 2, 3 ) == 2 );
static_assert( jkx::LastChargeCostSP( 9, 10 ) == 9 );
static_assert( jkx::LastChargeCostSP( 10, 10 ) == 10 );
static_assert( jkx::LastChargeCostSP( 19, 10 ) == 10 );
static_assert( jkx::LastChargeCostSP( 19, 0 ) == 0 );
static_assert( jkx::LastChargeCostSP( -1, 30 ) == 30 );
static_assert( jkx::ChargeLimitSP( 1, 2, 5 ) == 1 );
static_assert( jkx::ChargeLimitSP( 5, 2, 5 ) == 2 );
static_assert( jkx::ChargeLimitSP( 19, 2, 5 ) == 5 );
static_assert( jkx::ChargeLimitSP( -1, 2, 5 ) == 5 );
static_assert( jkx::ChargeLimitSP( 0, 0, 5 ) == 5 );
