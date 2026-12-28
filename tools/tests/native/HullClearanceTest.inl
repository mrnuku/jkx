// Copyright (C) 2026 JKX
#include "src/game/jkx/movement/HullClearance.h"

static_assert( jkx::CheckSpawnFloor( true, false, 0 ) );
static_assert( jkx::CheckSpawnFloor( false, true, 64 ) );
static_assert( !jkx::CheckSpawnFloor( true, true, 128 ) );
static_assert( !jkx::CheckSpawnFloor( false, false, 0 ) );
static_assert( jkx::HullClearance( true, 0.0f, true ) == jkx::hullClearance_t::Blocked );
static_assert( jkx::HullClearance( false, 0.0f, true ) == jkx::hullClearance_t::Raise );
static_assert( jkx::HullClearance( false, 0.75f, false ) == jkx::hullClearance_t::Blocked );
static_assert( jkx::HullClearance( false, 1.0f, false ) == jkx::hullClearance_t::Clear );
static_assert( jkx::ExpandDistance( -16, 16, 0.75f ) == 28 );
static_assert( jkx::ExpandDistance( -24, 32, 0.5f ) == 44 );
static_assert( jkx::NavigationMarker( jkx::gameVariant_t::JK2SP, 0, true ) );
static_assert( jkx::NavigationMarker( jkx::gameVariant_t::JK2SP, 1, false ) );
static_assert( !jkx::NavigationMarker( jkx::gameVariant_t::JK2MP, 16, false ) );
static_assert( jkx::NavigationMarker( jkx::gameVariant_t::JK3SP, 16, false ) );
static_assert( !jkx::NavigationMarker( jkx::gameVariant_t::JK3SP, 8, false ) );
static_assert( jkx::NavigationMarker( jkx::gameVariant_t::JK3MP, 8, false ) );
static_assert( !jkx::NavigationMarker( jkx::gameVariant_t::NONE, 16, true ) );
static_assert( jkx::NavigationTagHeight( -24.0f ) == -23.875f );
static_assert( jkx::NavigationNodeHeightJK3( -24.0f, false ) == -24.0f );
static_assert( jkx::NavigationNodeHeightJK3( -24.0f, true ) == -23.875f );
