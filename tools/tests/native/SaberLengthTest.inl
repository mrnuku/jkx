// Copyright (C) 2026 JKX
#include "src/game/jkx/weapon/SaberLength.h"

static_assert( jkx::BladeLengthJK2MP( true, 0 ) == 1.0f && jkx::BladeLengthJK2MP( true, 200 ) == 11.0f );
static_assert( jkx::BladeLengthJK2MP( true, 800 ) == 40.0f && jkx::BladeLengthJK2MP( false, 800 ) == 0.0f );
static_assert( jkx::DisplayBladeJK2MP( 1, true, 0, 1 ) == 40 && jkx::DisplayBladeJK2MP( 0, true, 0, 1 ) == 0 );
static_assert( jkx::DisplayBladeJK2MP( 1, true, 0, 0 ) == 1 && jkx::DisplayBladeJK2MP( 2, false, 0, 1 ) == 2 );
static_assert( jkx::ShowLoweringBlade( true, true, true ) && !jkx::ShowLoweringBlade( false, true, true ) );
static_assert( !jkx::ShowLoweringBlade( true, false, true ) && !jkx::ShowLoweringBlade( true, true, false ) );

constexpr bool CampaignBladeReversal( ) {
	const int first	  = jkx::BladeFinishSP( 0, true, 100, false );
	const int second  = jkx::BladeFinishSP( 0, true, 350, false );
	const int retract = jkx::BladeFinishSP( second, false, 600, false );
	const int resume  = jkx::BladeFinishSP( retract, true, 700, false );
	const int win	  = jkx::BladeFinishSP( resume, true, 701, true );
	return jkx::BladeProgressSP( first, 600 ) == 500 && jkx::BladeProgressSP( second, 600 ) == 250 &&
		   jkx::BladeProgressSP( retract, 600 ) == 250 && jkx::BladeProgressSP( retract, 850 ) == 0 &&
		   jkx::BladeProgressSP( resume, 700 ) == 150 && jkx::BladeProgressSP( resume, 1550 ) == 1000 &&
		   jkx::BladeProgressSP( win, 701 ) == 1000 && jkx::BladeFinishSP( win, true, 702, true ) == win;
}

static_assert( CampaignBladeReversal( ) );

constexpr bool ArenaBladeReversal( ) {
	jkx::bladeTravelJK3MP_t first;
	jkx::bladeTravelJK3MP_t second;
	first.Advance( true, 32, 100 );
	first.Advance( true, 32, 100 );
	second.Advance( false, 4, 100 );
	if ( first.length != 1.2f || second.length != 0 ) {
		return false;
	}
	first.Advance( true, 32, 200 );
	second.Advance( true, 4, 200 );
	first.Advance( false, 32, 300 );
	second.Advance( true, 4, 500 );
	if ( first.length < 0.199f || first.length > 0.201f || first.debounce != 100 || second.length != 4 ) {
		return false;
	}
	second.Advance( false, 4, 600 );
	return second.length == 2.8f && second.debounce == 600;
}

static_assert( ArenaBladeReversal( ) );
