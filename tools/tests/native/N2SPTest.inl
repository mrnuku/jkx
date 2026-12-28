// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/ai/Route.h"

static_assert( jkx::DirectRouteJK3( 109, -49, false, false, false ) == jkx::directRoute_t::DIRECT );
static_assert( jkx::DirectRouteJK3( 109, 50, false, false, true ) == jkx::directRoute_t::PROBE );
static_assert( jkx::DirectRouteJK3( 110, 0, false, false, false ) == jkx::directRoute_t::PATH );
static_assert( jkx::DirectRouteJK3( 399, 0, false, true, true ) == jkx::directRoute_t::DIRECT );
static_assert( jkx::DirectRouteJK3( 400, 0, false, true, true ) == jkx::directRoute_t::PATH );
static_assert( jkx::DirectRouteJK3( 499, 0, true, false, false ) == jkx::directRoute_t::NODE );
static_assert( jkx::DirectRouteJK3( 500, 0, true, false, false ) == jkx::directRoute_t::PATH );
static_assert( !jkx::NeighborEdgeJK3( 250, true, false ) );
static_assert( !jkx::NeighborEdgeJK3( 250, false, true ) );
static_assert( !jkx::NeighborEdgeJK3( 400, false, false ) );
static_assert( jkx::NeighborEdgeJK3( 399, false, false ) );
static_assert( jkx::AvoidSideJK3( 1, 2000, 2000, -0.5f ) == 1 );
static_assert( jkx::AvoidSideJK3( 1, 2000, 2001, -0.5f ) == -1 );
