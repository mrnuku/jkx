// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Model.h"

static_assert( jkx::HudModelLightMP( false ) == 182.f / 255.f );
static_assert( jkx::HudModelLightMP( true ) == 150.f / 255.f );
static_assert( jkx::HudModelDistanceMP( 56.f ) * 2.f == jkx::HudModelDistanceMP( 112.f ) );
static_assert( jkx::FLAG_X_MP == 32 );
static_assert( jkx::FlagSideMP( false, true ) == 32 && jkx::FlagSideMP( false, false ) == 32 );
static_assert( jkx::FlagSideMP( true, true ) == 25 && jkx::FlagSideMP( true, false ) == 15 );
static_assert( jkx::SiegeHudModelJK3MP( true, true, true ) );
static_assert( !jkx::SiegeHudModelJK3MP( false, true, true ) );
static_assert( !jkx::SiegeHudModelJK3MP( true, false, true ) );
static_assert( !jkx::SiegeHudModelJK3MP( true, true, false ) );
