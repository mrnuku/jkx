// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/combat/Radius.h"

namespace {
constexpr bool CheckBlastRays( jkx::gameVariant_t variant, bool solid, bool brush, bool midpoint, bool hitsTarget ) {
	return jkx::BlastExposure( variant, midpoint, solid, brush, !hitsTarget, hitsTarget );
}

static_assert( jkx::blastProbes[ 0 ].x == 0 && jkx::blastProbes[ 1 ].x == 15 && jkx::blastProbes[ 2 ].y == -15 );
static_assert( jkx::blastProbes[ 3 ].x == -15 && jkx::blastProbes[ 4 ].y == -15 );
static_assert( !CheckBlastRays( jkx::gameVariant_t::JK2SP, true, false, false, false ) );
static_assert( CheckBlastRays( jkx::gameVariant_t::JK3SP, true, false, false, false ) );
static_assert( !CheckBlastRays( jkx::gameVariant_t::JK3SP, true, true, false, false ) );
static_assert( CheckBlastRays( jkx::gameVariant_t::JK2SP, true, true, false, true ) );
static_assert( CheckBlastRays( jkx::gameVariant_t::JK3SP, true, true, false, true ) );
static_assert( CheckBlastRays( jkx::gameVariant_t::JK2MP, true, true, true, true ) );
static_assert( !CheckBlastRays( jkx::gameVariant_t::JK2MP, true, true, false, true ) );
static_assert( !CheckBlastRays( jkx::gameVariant_t::JK3MP, false, false, false, true ) );
static_assert( CheckBlastRays( jkx::gameVariant_t::JK3MP, true, true, false, false ) );
static_assert( !jkx::BlastExposure( jkx::gameVariant_t::JK3MP, true, false, false, false, false ) );
static_assert( jkx::BlastFalloff( 100, 0, 0.5f ) == 50 );
static_assert( jkx::BlastFalloff( 100, 120, 120 ) == 0 );
static_assert( int( jkx::BlastFalloff( 75, 120, 90 ) ) == 18 );
static_assert( jkx::VehicleBlastDamageJK3( 60, 300, 1 ) == 60 );
static_assert( jkx::VehicleBlastDamageJK3( 60, 301, -1 ) == 60 );
static_assert( jkx::VehicleBlastDamageJK3( 60, 301, 0.25f ) == 45 );
static_assert( jkx::VehicleBlastDamageJK3( 60, 301, 1 ) == 0 );
}
