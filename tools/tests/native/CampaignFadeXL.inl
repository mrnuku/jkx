// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/script/MissionMotion.h"

constexpr bool CheckCampaignFadeXL( ) {
	jkx::planetMotionJK3SP_t planets;
	const float				 first = planets.Paint( 100, 0 );
	if ( first != 1.f / 15 || planets.Paint( 110, -1 ) != 0 || planets.items[ 0 ].value != first ) {
		return false;
	}
	// A second planet starts from its authored rect while the first
	// continues out of sight. Reopening retains its interval deadline.
	if ( planets.Paint( 111, 1 ) != first || planets.Paint( 112, 0 ) != first * 2 ) {
		return false;
	}
	if ( planets.Paint( 122, 0 ) != first * 2 + ( 1 - first * 2 ) / 15 ) {
		return false;
	}
	for ( int i = 1; i <= 16; ++i ) {
		planets.Paint( 122 + i * 11, -1 );
	}
	return planets.Paint( 320, 0 ) == 1 && planets.Paint( 321, 1 ) == 1 && planets.Paint( 322, 2 ) == first;
}

static_assert( CheckCampaignFadeXL( ) );
static_assert( jkx::MissionPlanetFrameJK3SP( 124 ) == 0 && jkx::MissionPlanetFrameJK3SP( 125 ) == 1 );
static_assert( jkx::MissionPlanetFrameJK3SP( 3999 ) == 31 && jkx::MissionPlanetFrameJK3SP( 4000 ) == 0 );
