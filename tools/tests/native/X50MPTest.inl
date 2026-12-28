// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/ai/Airborne.h"

static_assert( !jkx::IsProbeOrder( "bs_follow_leader" ) );
static_assert( jkx::IsProbeOrder( "" ) && jkx::IsProbeOrder( "BS_STAND_GUARD" ) );
static_assert( jkx::IsProbeOrder( "bs_patrol" ) && jkx::IsProbeOrder( "bs_stand_and_shoot" ) );
static_assert( jkx::IsProbeOrder( "bs_hunt_and_kill" ) && !jkx::IsProbeOrder( "bs_cinematic" ) );
static_assert( !jkx::AirborneRouteJK3MP( false, false, 128 * 128 + 0.75f ) );
static_assert( jkx::AirborneRouteJK3MP( false, false, 128 * 128 + 1 ) );
static_assert( jkx::AirborneRouteJK3MP( true, false, 1 ) && !jkx::AirborneRouteJK3MP( true, true, 1 ) );
static_assert( !jkx::AirborneStrafe( true, 10, 10 ) && jkx::AirborneStrafe( true, 11, 10 ) );
static_assert( !jkx::AirborneStrafe( false, 11, 10 ) && !jkx::ProbeCanStrafe( 0.9f ) );
static_assert( jkx::AirborneRouteHeightJK3MP( -2, 0, false ) == -2 );
static_assert( jkx::AirborneRouteHeightJK3MP( 14, 80, true ) == 14 );
static_assert( jkx::AirborneRouteHeightJK3MP( 14, -80, false ) == -64 );
static_assert( jkx::ProbeRanged( false, false, true, false ).fire );
static_assert( !jkx::ProbeRanged( false, true, true, false ).fire );
static_assert( !jkx::ProbeRanged( true, true, true, true ).face );
static_assert( jkx::ProbeDrops( 30, true, false, 0 ) && !jkx::ProbeDrops( 30, false, true, 0.99f ) );
static_assert( jkx::ProbeDrops( 29, false, false, 1 ) && !jkx::ProbeDrops( 30, false, false, 1 ) );
static_assert( jkx::ProbeCombatHeight( 4, -8 ) == 4 && jkx::ProbeCombatHeight( 4, -25 ) == -6 );
