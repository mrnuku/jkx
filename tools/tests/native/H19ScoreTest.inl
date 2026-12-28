// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ScoreFeedback.h"

static_assert( jkx::PlumHeightMP( 20, 0 ) == 0 && jkx::PlumHeightMP( 21, 0 ) == 21 );
static_assert( jkx::PlumHeightMP( 80, 100 ) == 60 && jkx::PlumHeightMP( 79, 100 ) == 79 );
static_assert( jkx::PlumColorMP( -1 ) == 0xff1111 && jkx::PlumColorMP( 1 ) == 0xffffff );
static_assert( jkx::PlumColorMP( 2 ) == 0x00ff00 && jkx::PlumColorMP( 10 ) == 0xffff00 );
static_assert( jkx::PlumColorMP( 20 ) == 0x0000ff && jkx::PlumColorMP( 50 ) == 0xff00ff );
static_assert( jkx::PlaceSuffixMP( 1 ) == 1 && jkx::PlaceSuffixMP( 11 ) == 0 && jkx::PlaceSuffixMP( 13 ) == 0 );
static_assert( jkx::PlaceSuffixMP( 21 ) == 1 && jkx::PlaceSuffixMP( 22 ) == 2 && jkx::PlaceSuffixMP( 23 ) == 3 );
static_assert( jkx::KillKeyMP( false, 12 )[ 7 ] == 'S' && jkx::KillKeyMP( true, 12 )[ 7 ] == 'M' );
static_assert( jkx::SuicideKeyMP( true, 14 )[ 8 ] == 'E' && jkx::SuicideKeyMP( false, 14 )[ 8 ] == 'G' );

static constexpr bool ObituaryMethodsMP( ) {
	for ( int cause = 0; cause <= int( jkx::obituaryCause_t::Fall ); ++cause ) {
		for ( int method = 0; method <= 16; ++method ) {
			const int event = jkx::ObituaryMethodMP( method, jkx::obituaryCause_t( cause ) );
			if ( event > 255 || jkx::ScoringMethodMP( event ) != method ||
				 int( jkx::ObituaryCauseMP( event ) ) != cause ) {
				return false;
			}
		}
	}
	return true;
}

static_assert( ObituaryMethodsMP( ) );
static_assert( jkx::ObituaryMethodMP( 17, jkx::obituaryCause_t::DarkForce ) == 17 );
static_assert( jkx::ScoringMethodMP( 255 ) == 255 );
static_assert( jkx::ObituaryKeyMP( jkx::obituaryCause_t::DarkForce, false )[ 7 ] == 'D' );
static_assert( jkx::ObituaryKeyMP( jkx::obituaryCause_t::FlechetteMine, true )[ 8 ] == 'E' );
