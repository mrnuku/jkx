// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/ai/WaypointPolicy.h"

static constexpr bool CheckAutoConnectJK3( ) {
	int count = 0;
	if ( jkx::AutoConnectJK3( -60.5f, 90, true, count ) || jkx::AutoConnectJK3( 60.5f, 90, true, count ) ||
		 jkx::AutoConnectJK3( 0, 500.5f, true, count ) || count != 0 ) {
		return false;
	}
	if ( !jkx::AutoConnectJK3( 60, 500, false, count ) || count != 0 || !jkx::AutoConnectJK3( -60, 250, true, count ) ||
		 count != 1 ) {
		return false;
	}
	count = 0;
	return !jkx::AutoConnectJK3( 0, 250.5f, true, count ) && count == 1 && !jkx::AutoConnectJK3( 0, 1, true, count ) &&
		   count == 2 && jkx::AutoConnectJK3( 0, 500, false, count ) && count == 2;
}

static_assert( CheckAutoConnectJK3( ) );
static_assert( jkx::NodeDistanceJK3( 1000, -30, false, false ) == 1000 );
static_assert( jkx::NodeDistanceJK3( 1000, 31, true, true ) == 45883 );
static_assert( jkx::NodeDistanceJK3( 20000, -137, false, false ) == 38769 );
static_assert( jkx::NodeDistanceJK3( 20000, 137.25f, false, false ) == -1 );
static_assert( jkx::NodeDistanceJK3( 300000, 50, true, true ) == 947500 );
static_assert( jkx::NodeDistanceJK3( 300001, -50, false, false ) == -1 );
static_assert( jkx::WaypointHandleJK3( 0 ) == 0x40000000 );
static_assert( jkx::WaypointEntityJK3( jkx::WaypointHandleJK3( 4092 ) ) == 4092 );
static_assert( jkx::WaypointHandleJK3( -1 ) == -1 && jkx::WaypointHandleJK3( 4093 ) == -1 );
static_assert( jkx::WaypointHandleJK3( 0x7fffffff ) == -1 );
static_assert( jkx::WaypointEntityJK3( 0x3fffffff ) == -1 && jkx::WaypointEntityJK3( 0x40000ffd ) == -1 );
static_assert( jkx::WaypointEntityJK3( -2147483647 - 1 ) == -1 && jkx::WaypointEntityJK3( 0x7fffffff ) == -1 );

static_assert( jkx::WaypointEdgeAllowedJK3( false, false, false, false, false ) );
static_assert( !jkx::WaypointEdgeAllowedJK3( false, true, false, false, true ) );
static_assert( !jkx::WaypointEdgeAllowedJK3( true, false, false, false, true ) );
static_assert( jkx::WaypointEdgeAllowedJK3( true, false, false, true, false ) );
static_assert( !jkx::WaypointEdgeAllowedJK3( false, true, true, true, false ) );
static_assert( jkx::WaypointEdgeAllowedJK3( false, true, true, true, true ) );
static_assert( !jkx::KeepWaypointJetJK3( true, 1.0f ) );
static_assert( !jkx::KeepWaypointJetJK3( false, 0.9f ) );
static_assert( jkx::KeepWaypointJetJK3( false, 0.901f ) );
