// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/RoutePolicy.h"

static_assert( jkx::WithinNodeRadius( 99, -17, 10 ) );
static_assert( !jkx::WithinNodeRadius( 100, 0, 10 ) );
static_assert( !jkx::WithinNodeRadius( 1, 18, 10 ) );
static_assert( !jkx::WithinNodeRadius( 1, -18, 10 ) );
static_assert( jkx::RouteNearEnd( 0.75f, 64, 16, -48, false ) );
static_assert( !jkx::RouteNearEnd( 0.74f, 64, 16, -48, false ) );
static_assert( !jkx::RouteNearEnd( 0.75f, 64, 16, 49, false ) );
static_assert( jkx::RouteNearEnd( 0.75f, 64, 16, 49, true ) );
static_assert( !jkx::LargeRouteHullJK3( 20, 60 ) );
static_assert( jkx::LargeRouteHullJK3( 21, 60 ) && jkx::LargeRouteHullJK3( 20, 61 ) );
static_assert( jkx::EdgeDangerJK3( 0, 0 ) == 0 && jkx::EdgeDangerJK3( 100, 100 ) == 0 );
static_assert( jkx::EdgeDangerJK3( 50, 100 ) == 0.25f );
static_assert( jkx::DecayDangerJK3( 0.25f, 49 ) == 0.25f );
static_assert( jkx::DecayDangerJK3( 0.25f, 2450 ) > 0 && jkx::DecayDangerJK3( 0.25f, 2500 ) == 0 );
static_assert( jkx::DecayDangerJK3( 1, 10000 ) == 0 );
static_assert( jkx::RouteCostJK3( 100, true, 0.25f ) == 2100 );
static_assert( jkx::RouteCostJK3( 100, false, 0.25f ) == 2600 );
static_assert( jkx::RegionBiasJK3( 1, -1, -1 ) == 0 );
static_assert( jkx::RegionBiasJK3( 1, 2, 1 ) == 10000 );
static_assert( jkx::RegionBiasJK3( 1, 1, 2 ) == 90000 );
static_assert( jkx::RegionBiasJK3( 0, 2, 3 ) == 100000 );
static_assert( !jkx::InsideEdgeJK3( 0 ) && jkx::InsideEdgeJK3( 0.5f ) && !jkx::InsideEdgeJK3( 1 ) );
