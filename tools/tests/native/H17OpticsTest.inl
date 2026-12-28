// Copyright (C) 2026 JKX
#include "src/game/jkx/gamesys/Optics.h"
#include "src/game/jkx/mp/ForceLoadout.h"

static_assert( jkx::ZoomScale( 40.f, true, false ) == 51.5f );
static_assert( jkx::ZoomScale( 25.f, true, true ) == 51.5f );
static_assert( jkx::ZoomScale( 40.f, false, true ) == 81.f );
static_assert( jkx::ScopeCharge( 4000, -1 ) == 0.f );
static_assert( jkx::ScopeCharge( 1750, 1000 ) == 0.5f );
static_assert( jkx::ScopeCharge( 3000, 1000 ) == 1.f );
static_assert( jkx::GoggleLightOffsetSP( 0.f, 0.f ) == 64.f );
static_assert( jkx::GoggleLightOffsetSP( 1.f, 0.f ) == -63.5f );
static_assert( jkx::GoggleLightOffsetSP( 0.f, .5f ) == 14.f );
static_assert( jkx::GoggleLightOffsetSP( 1.f, 1.f ) == -81.f );
static_assert( !jkx::ShowBearing( -10, 3.f ) );
static_assert( jkx::PromptForceRankMP( false, false, false ) );
static_assert( !jkx::PromptForceRankMP( false, true, false ) );
static_assert( !jkx::PromptForceRankMP( false, false, true ) );
static_assert( !jkx::PromptForceRankMP( true, false, false ) );

static_assert( jkx::OpticPulse( -1 ) == 0 && jkx::OpticPulse( 0 ) == 0.25f && jkx::OpticPulse( 1 ) == 1 );
