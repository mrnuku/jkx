// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/hud/Radar.h"

// Ordinary teammates drop off the disc beyond 80%. Moving vehicles and
// objective icons stay on its edge regardless of the authored range.
static_assert( jkx::RadarDistanceJK3MP( 2000, 2500, false ) == 48 );
static_assert( jkx::RadarDistanceJK3MP( 2001, 2500, false ) < 0 );
static_assert( jkx::RadarDistanceJK3MP( 2001, 2500, true ) == 48 );
static_assert( jkx::RadarDistanceJK3MP( 2000, 5000, false ) == 24 );
static_assert( jkx::RadarScaleJK3MP( 1024, true, false ) == 2 );
static_assert( jkx::RadarScaleJK3MP( 1024, false, false ) == 1.5f );
static_assert( jkx::RadarScaleJK3MP( 1024, false, true ) == 1.25f );
static_assert( jkx::RadarScaleJK3MP( -4096, false, true ) == .5f );
static_assert( jkx::RadarScaleJK3MP( -512, true, false ) == .5f );
static_assert( jkx::RadarVoiceJK3MP( 2000, 1000 ) == 1 );
static_assert( jkx::RadarVoiceJK3MP( 2000, 2500 ) == .5f );
static_assert( jkx::RadarVoiceJK3MP( 2000, 4000 ) == 0 );
static_assert( jkx::BracketSizeJK3MP( 0, 64 ) == 25600 );
static_assert( jkx::BracketSizeJK3MP( 4000, 640 ) == 64 );
static_assert( jkx::BracketSizeJK3MP( 30000, 64 ) == 1 );
static_assert( jkx::ShowObjectiveJK3MP( 2, 1, true ) );
static_assert( !jkx::ShowObjectiveJK3MP( 2, 2, true ) );
static_assert( !jkx::ShowObjectiveJK3MP( 2, 1, false ) );
static_assert( !jkx::ShowObjectiveJK3MP( 17, 0, true ) );
