// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/Orbit.h"

static_assert( jkx::OrbitPowerMP( 0, 0 ) == -1 );
static_assert( jkx::OrbitPowerMP( 1 << 17, 0 ) == 17 );
static_assert( jkx::OrbitPowerMP( 1 << 17, 1 ) == -1 );
static_assert( jkx::OrbitPowerMP( 0x30081, 0 ) == 0 );
static_assert( jkx::OrbitPowerMP( 0x30081, 1 ) == 7 );
static_assert( jkx::OrbitPowerMP( 0x30081, 2 ) == 16 );
static_assert( jkx::OrbitPowerMP( 0x30081, 3 ) == -1 );
static_assert( jkx::OrbitPhaseMP( 2047, 0 ) == 255 && jkx::OrbitPhaseMP( 2048, 1 ) == 0 );
static_assert( jkx::OrbitPhaseMP( 1535, 2 ) == 255 && jkx::OrbitPhaseMP( 1536, 2 ) == 0 );
static_assert( jkx::OrbitGlowMP( jkx::forceLoadout_t::Lightning ) == 1 );
static_assert( jkx::OrbitGlowMP( jkx::forceLoadout_t::Heal ) == 7 );
static_assert( jkx::OrbitGlowMP( jkx::forceLoadout_t::SaberDefense ) == 2 );
static_assert( jkx::OrbitGlowMP( jkx::forceLoadout_t::See ) == 6 );
static_assert( jkx::HolocronGlowRateMP( false ) == 0.002f && jkx::HolocronGlowRateMP( true ) == 0.004f );
static_assert( jkx::HolocronGlowAlphaMP( 1, 0.03125f ) == 1.0f );
static_assert( jkx::HolocronGlowAlphaMP( 7, 0.03125f ) == 0.5625f );
static_assert( jkx::HolocronGlowAlphaMP( 2, 0.03125f ) == 0.5625f );
static_assert( jkx::HolocronGlowAlphaMP( 6, 0.03125f ) == 0.1875f );
