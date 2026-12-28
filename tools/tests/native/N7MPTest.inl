// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/FollowRoute.h"

namespace {
static_assert( jkx::RouteCostJK3MP( 2.75f, 4.5f, 12 ) == 19 );
static_assert( jkx::RouteLookupJK3MP( 99, -1, 100, 1, 0 ) == jkx::routeLookup_t::Wait );
static_assert( jkx::RouteLookupJK3MP( 99, 1, 0, -1, 100 ) == jkx::routeLookup_t::Wait );
static_assert( jkx::RouteLookupJK3MP( 100, -1, 100, -1, 100 ) == jkx::routeLookup_t::Search );
static_assert( jkx::RouteLookupJK3MP( 100, 0, 101, 2, 101 ) == jkx::routeLookup_t::Cached );
static_assert( jkx::RouteLookupJK3MP( 100, 0, 101, 2, 100 ) == jkx::routeLookup_t::Search );
static_assert( !jkx::RetryRouteJK3MP( false, 1, 2 ) );
static_assert( !jkx::RetryRouteJK3MP( true, 1, 1 ) );
static_assert( jkx::RetryRouteJK3MP( true, 0, 1 ) );

constexpr bool FailedNodesJK3MP( ) {
	jkx::arenaRoute_t route;
	route.from = 0;
	route.Fail( 100 );
	route.Fail( 300 );
	if ( route.checkFailed != 5100 || !route.Failed( 0 ) || route.failed[ 1 ] ) {
		return false;
	}
	for ( int i = 1; i <= 8; ++i ) {
		route.from = i;
		route.Fail( 500 );
	}
	return !route.Failed( 0 ) && route.Failed( 1 ) && route.Failed( 8 ) && route.checkFailed == 5100;
}

static_assert( FailedNodesJK3MP( ) );
}

namespace {
constexpr bool SharedRouteJK3MP( ) {
	jkx::failedEdge_t edge = { 0, 3, 0 };
	edge.Delay( 200, 1000 );
	if ( !edge.Matches( 3, 0 ) || edge.Matches( 3, 1 ) || edge.Due( 2200 ) || !edge.Due( 2201 ) ) {
		return false;
	}
	edge.Delay( 2201, 0 );
	if ( edge.Due( 3201 ) || !edge.Due( 3202 ) ) {
		return false;
	}
	const jkx::routeEndpoint_t target = { 123, 0, 500 };
	int						   node	  = -1;
	int						   until  = 0;
	target.Read( 123, node, until );
	if ( node != 0 || until != 500 ) {
		return false;
	}
	target.Read( 124, node, until );
	return node == -1 && until == 0;
}

static_assert( SharedRouteJK3MP( ) );
}
