// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3/vehicle/Damage.h"

static_assert( !jkx::RechargeShieldJK3( 399, 400, 1, 100 ) );
static_assert( jkx::RechargeShieldJK3( 400, 400, 1, 100 ) );
static_assert( jkx::RechargeShieldJK3( 401, 400, 2, 100 ) );
static_assert( !jkx::RechargeShieldJK3( 800, 400, 0, 100 ) );
static_assert( !jkx::RechargeShieldJK3( 800, 400, 100, 100 ) );
static_assert( !jkx::RechargeShieldJK3( 800, 0, 5, 100 ) );
static_assert( jkx::ShieldTenthsJK3( 99, 100 ) == 9 );
static_assert( jkx::ShieldTenthsJK3( 0, 0 ) == 0 );
static_assert( jkx::VehicleDeathDelayJK3( 0, 2450 ) == 2450 );
static_assert( jkx::VehicleDeathDelayJK3( -1, 2450 ) == -1 );
static_assert( jkx::VehicleDeathDelayJK3( 10000, 2450 ) == 10000 );
