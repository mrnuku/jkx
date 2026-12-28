// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/hud/SiegeMenu.h"

static_assert( jkx::SiegeScrollClickJK3MP( 611, 358, 390 ).delta == 0 );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 358, 390 ).delta == -1 );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 372, 390 ).delta == 0 );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 373, 390 ).delta == -6 );
static_assert( !jkx::SiegeScrollClickJK3MP( 626, 390, 390 ).drag );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 391, 390 ).drag );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 406, 390 ).delta == 0 );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 424, 390 ).delta == 6 );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 426, 390 ).delta == 1 );

constexpr bool SiegeCaptureXL( ) {
	jkx::siegeCaptureJK3MP_t capture;
	int						 first = 1;
	capture.Begin( { 1, false }, 430, 100 );
	capture.Repeat( 600, 620, 430, 9, first );
	if ( first != 1 || capture.scroll.interval != 460 ) {
		return false;
	}
	capture.Repeat( 601, 620, 430, 9, first );
	capture.Repeat( 1200, 640, 430, 9, first );
	if ( first != 2 ) {
		return false;
	}
	capture.Repeat( 2000, 620, 430, 9, first );
	if ( first != 3 ) {
		return false;
	}
	capture.Begin( { 6, false }, 415, 2100 );
	if ( capture.active ) {
		return false;
	}
	capture.Begin( { 0, true }, 386, 2200 );
	capture.Drag( 386, 9, first );
	if ( first != 3 || capture.DrawThumb( 386, first, 9 ) != 378 ) {
		return false;
	}
	capture.Drag( 400, 9, first );
	if ( first != 4 || capture.DrawThumb( 400, first, 9 ) != 392 ) {
		return false;
	}
	capture.Drag( 470, 9, first );
	capture.active = false;
	capture.Drag( 365, 9, first );
	return first == 9 && capture.DrawThumb( 390, first, 9 ) == 407;
}

static_assert( SiegeCaptureXL( ) );

static_assert( jkx::SiegeFeedHitJK3MP( 327, 248 ) == -1 );
static_assert( jkx::SiegeFeedHitJK3MP( 328, 248 ) == 0 );
static_assert( jkx::SiegeFeedHitJK3MP( 480, 260 ) == -1 );
static_assert( jkx::SiegeFeedHitJK3MP( 481, 260 ) == 1 );
static_assert( jkx::SiegeFeedHitJK3MP( 631, 351 ) == 2 );
static_assert( jkx::SiegeFeedHitJK3MP( 631, 352 ) == -1 );

constexpr bool SiegeFeedXL( ) {
	jkx::siegeFeedJK3MP_t feed;
	if ( feed.Hit( 0, 1, 1 ) != -1 || feed.Navigate( 0, 1, false ) ) {
		return false;
	}
	feed.count = 6;
	if ( feed.Scroll( 0 ).Limit( ) != 2 || feed.Hit( 0, 135, 35 ) != 3 || feed.Hit( 0, 136, 35 ) != -1 ||
		 feed.Hit( 0, 1, 36 ) != -1 ) {
		return false;
	}
	feed.cursor = feed.Hit( 0, 103, 1 );
	if ( feed.choice || !feed.Navigate( 0, 1, false ) || feed.choice != 4 || feed.first != 1 ) {
		return false;
	}
	feed = { 12 };
	if ( !feed.Navigate( 2, 1, true ) || feed.first != 1 || feed.choice != 9 || feed.Scroll( 2 ).Limit( ) != 3 ) {
		return false;
	}
	return feed.Navigate( 2, 1, true ) && feed.first == 3 && feed.choice == 11 && feed.Hit( 2, 305, 1 ) == 11;
}

static_assert( SiegeFeedXL( ) );

constexpr bool SiegeWrapXL( const char *text, int limit, int first, int end, int next, bool unspaced = false ) {
	int					   cursor = 0;
	const jkx::scrollLineMP_t line	 = jkx::ScrollLineJK3MP( text, cursor, unspaced, jkx::siegeDescriptionWidth,
															 [ text, limit ]( int start, int &at, unsigned int &ch ) {
															   ch = text[ at ] == '#' ? 0x3002 : text[ at ];
															   ++at;
															   while ( ( text[ at ] & 0xc0 ) == 0x80 ) {
																   ++at;
															   }
															   return at - start >= limit ? 274.f : 273.f;
															 } );
	return line.start == first && line.end == end && cursor == next;
}

static_assert( SiegeWrapXL( "  ab:cd", 5, 2, 5, 5 ) );
static_assert( SiegeWrapXL( "a bcde", 5, 0, 2, 2 ) );
static_assert( SiegeWrapXL( "abcdef", 5, 0, 4, 4 ) );
static_assert( SiegeWrapXL( "\r\nx", 5, 0, 0, 2 ) );
static_assert( SiegeWrapXL( "a\xc3\xa9", 3, 0, 1, 1 ) );
static_assert( SiegeWrapXL( "\xc3\xa9", 1, 0, 2, 2 ) );
static_assert( SiegeWrapXL( "a#b", 2, 0, 2, 2, true ) );
