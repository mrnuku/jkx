// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/ai/Relocation.h"

static constexpr bool CheckNavigationRelocation( jkx::gameVariant_t variant ) {
	int		   currentArea = 9;
	int		   pathArea	   = 21;
	int		   pathLength  = 3;
	int		   pathTime	   = 2000;
	const bool cleared = jkx::InvalidateRouteAfterRelocation( variant, currentArea, pathArea, pathLength, pathTime );
	if ( variant == jkx::gameVariant_t::JK3SP ) {
		return cleared && currentArea == 0 && pathArea == 0 && pathLength == 0 && pathTime == 0;
	}
	return !cleared && currentArea == 9 && pathArea == 21 && pathLength == 3 && pathTime == 2000;
}

static_assert( CheckNavigationRelocation( jkx::gameVariant_t::JK2SP ) );
static_assert( CheckNavigationRelocation( jkx::gameVariant_t::JK2MP ) );
static_assert( CheckNavigationRelocation( jkx::gameVariant_t::JK3SP ) );
static_assert( CheckNavigationRelocation( jkx::gameVariant_t::JK3MP ) );

static_assert( jkx::WaypointRecoveryJK3( 2000, false, 0, true, true, false ) == jkx::waypointRecovery_t::NONE );
static_assert( jkx::WaypointRecoveryJK3( 8000, false, 0, true, true, false ) == jkx::waypointRecovery_t::GOAL );
static_assert( jkx::WaypointRecoveryJK3( 8001, true, 22500, true, true, false ) == jkx::waypointRecovery_t::GOAL );
static_assert( jkx::WaypointRecoveryJK3( 8001, true, 22501, true, true, false ) == jkx::waypointRecovery_t::PREVIOUS );
static_assert( jkx::WaypointRecoveryJK3( 15000, false, 0, true, true, false ) == jkx::waypointRecovery_t::PREVIOUS );
static_assert( jkx::WaypointRecoveryJK3( 15001, false, 0, true, true, true ) == jkx::waypointRecovery_t::PREVIOUS );
static_assert( jkx::WaypointRecoveryJK3( 15001, false, 0, true, false, false ) == jkx::waypointRecovery_t::PREVIOUS );
static_assert( jkx::WaypointRecoveryJK3( 15001, false, 0, false, true, false ) == jkx::waypointRecovery_t::GOAL );
static_assert( jkx::WaypointRecoveryJK3( 15001, false, 0, true, true, false ) == jkx::waypointRecovery_t::TELEPORT );
