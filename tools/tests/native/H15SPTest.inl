// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/hud/Vehicle.h"
#include "src/game/jkx/ai/ActorFeedback.h"

static_assert( jkx::EmplacedMaximumSP( false, true, 100, 300 ) == 300 );
static_assert( jkx::EmplacedMaximumSP( false, false, 100, 300 ) == 100 );
static_assert( jkx::EmplacedMaximumSP( true, true, 100, 300 ) == 100 );
static_assert( !jkx::VehicleFlashSP( 800, 900, 800 ) );
static_assert( jkx::VehicleFlashSP( 900, 900, 800 ) );
static_assert( !jkx::VehicleFlashSP( 901, 900, 800 ) );
static_assert( jkx::VehicleArmorSP( 100, 50 ) == 2.f );
static_assert( jkx::VehicleArmorSP( 100, 0 ) == 0.f );
static_assert( !jkx::SightHealthJK3SP( 3, false, 1, 100, 422.f * 422.f ) );
static_assert( jkx::SightHealthJK3SP( 3, false, 1, 100, 421.f * 421.f ) );

constexpr bool TestSightBarOrderJK3SP( ) {
	jkx::sightBarsJK3SP_t bars;
	for ( int i = 40; i > 0; --i ) {
		bars.Add( i );
	}
	bars.Add( 80 );
	if ( bars.count != 32 || bars.subjects[ 0 ] != 1 || bars.subjects[ 31 ] != 32 ) {
		return false;
	}
	bars.Add( 1 );
	return bars.count == 32 && bars.subjects[ 1 ] == 1 && bars.subjects[ 31 ] == 31;
}

static_assert( TestSightBarOrderJK3SP( ) );
