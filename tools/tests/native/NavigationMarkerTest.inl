// Copyright (C) 2026 JKX
#include "src/game/jkx/movement/HullClearance.h"

static_assert( jkx::WaypointHalfWidth( jkx::gameVariant_t::JK3MP, false ) == 15.0f );
static_assert( jkx::WaypointHalfWidth( jkx::gameVariant_t::JK2SP, false ) == 16.0f );
static_assert( jkx::WaypointHalfWidth( jkx::gameVariant_t::JK3SP, true ) == 2.0f );
static_assert( jkx::WaypointStartHeight( jkx::gameVariant_t::JK3SP, false, 2, 5 ) == 133.0f );
static_assert( jkx::WaypointStartHeight( jkx::gameVariant_t::JK2SP, false, 2, 5 ) == 5.0f );
static_assert( jkx::WaypointStartHeight( jkx::gameVariant_t::JK3SP, true, 2, 5 ) == 5.0f );
static_assert( jkx::WaypointDistance( jkx::gameVariant_t::JK2SP, 31, 0.5f ) == 15.0f );
static_assert( jkx::WaypointDistance( jkx::gameVariant_t::JK3MP, 31, 0.5f ) == 15.0f );
static_assert( jkx::WaypointDistance( jkx::gameVariant_t::JK3SP, 31, 0.5f ) == 15.5f );
static_assert( jkx::WaypointRadius( jkx::gameVariant_t::JK3SP, false, 15.5f ) == 31.5f );
static_assert( jkx::WaypointRadius( jkx::gameVariant_t::JK3SP, true, 0 ) == 2.0f );
static_assert( jkx::WaypointRadius( jkx::gameVariant_t::JK3MP, false, 15 ) == 15.0f );
static_assert( jkx::NavigationGoalRadius( 16, 0 ) == 12 );
static_assert( jkx::NavigationGoalRadius( 16, 22.75f ) == 22 );
static_assert( jkx::NavigationGoalRadius( 4, 33 ) == 4 );
static_assert( !jkx::NavigationGoalDistance( jkx::gameVariant_t::JK3SP, 144, 12 ) );
static_assert( jkx::NavigationGoalDistance( jkx::gameVariant_t::JK2SP, 144, 12 ) );
