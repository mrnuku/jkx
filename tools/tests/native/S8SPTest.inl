// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/weapon/SaberFlight.h"

static_assert( !jkx::RecallFlyingSaberSP( 2, 1000, false, false, false ) );
static_assert( jkx::RecallFlyingSaberSP( 2, 1001, false, false, false ) );
static_assert( jkx::RecallFlyingSaberSP( 1, 200, true, true, false ) );
static_assert( !jkx::RecallFlyingSaberSP( 2, 3000, true, true, false ) );
static_assert( jkx::RecallFlyingSaberSP( 2, 3001, true, false, false ) );
static_assert( !jkx::RecallFlyingSaberSP( 3, 3001, true, true, false ) );
static_assert( jkx::RecallFlyingSaberSP( 3, 200, true, false, true ) );
static_assert( !jkx::RecoverDroppedSaberSP( 20000, -1, false ) );
static_assert( !jkx::RecoverDroppedSaberSP( 16000, 1000, true ) );
static_assert( jkx::RecoverDroppedSaberSP( 16001, 1000, true ) );
static_assert( jkx::RecoverDroppedSaberSP( 6001, 1000, false ) );
static_assert( jkx::ThrowableProfileJK3SP( false, true, 2, 1, false ) );
static_assert( !jkx::ThrowableProfileJK3SP( false, true, 2, 3, false ) );
static_assert( !jkx::ThrowableProfileJK3SP( false, true, 2, 1, true ) );
static_assert( jkx::FlightMaskJK3SP( 2, true, false, 3 ) == 1 );
static_assert( jkx::FlightMaskJK3SP( 2, true, true, 0 ) == 3 );
static_assert( jkx::FlightMaskJK3SP( 2, true, true, 1 ) == 1 );
static_assert( jkx::RateFlightTargetSP( false, -1, -0.5f, 0.0f ) );
static_assert( !jkx::RateFlightTargetSP( true, -1, -0.5f, 0.0f ) );
static_assert( jkx::RateFlightTargetSP( true, -2, -0.5f, 0.0f ) );
static_assert( jkx::BreakFlightBrushSP( false, 1, false ) );
static_assert( !jkx::BreakFlightBrushSP( true, 32, true ) );
static_assert( !jkx::BreakFlightBrushSP( true, 0, false ) );
static_assert( jkx::BreakFlightBrushSP( true, 16, true ) );
