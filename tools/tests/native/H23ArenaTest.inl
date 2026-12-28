// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/SaberMenu.h"

namespace {
constexpr bool SaberPopupReversalH23( ) {
	jkx::saberTransition_t popup( true );
	popup.Select( true, 1 );
	// Each action starts at the last painted screen rect, including the
	// popup's one-unit border. Equal time never consumes another step.
	for ( int i = 0; i < 5; ++i ) {
		const int	now	  = 100 + 21 * i;
		const float y	  = popup.PrimaryY( now );
		const float x	  = popup.hilt.other;
		const float error = y - ( 21.f - 41.f * ( i + 1 ) / 5.f );
		if ( error < -.0001f || error > .0001f || popup.PrimaryY( now + 20 ) != y || popup.hilt.other != x ) {
			return false;
		}
	}
	popup.Select( true, 0 );
	const float singleStart = popup.PrimaryY( 204 );
	if ( singleStart < 20.9999f || singleStart > 21.0001f ) {
		return false;
	}
	for ( int i = 0; i < 10; ++i ) {
		const float error = popup.PrimaryY( 205 + 21 * i ) - ( 21.f - 21.f * ( i + 1 ) / 10.f );
		if ( error < -.0001f || error > .0001f ) {
			return false;
		}
	}
	// Reverse a partly completed move. A late paint steps just once and
	// does not start the three full-screen companion transitions.
	popup.Select( true, 1 );
	const float mid = popup.PrimaryY( 900 );
	if ( mid < 28.7999f || mid > 28.8001f ) {
		return false;
	}
	popup.Select( true, 0 );
	const float start = mid + 41;
	return popup.PrimaryY( 920 ) == start && popup.PrimaryY( 921 ) == start - start / 10 && !popup.middle.active &&
		   !popup.bottom.active && !popup.style.active;
}

static_assert( SaberPopupReversalH23( ) );

constexpr jkx::saberListMP_t singleListH23 = { 98, 120, 10, 9, 0 };
constexpr jkx::saberListMP_t secondListH23 = { 162, 55, 10, 0, 7 };
constexpr jkx::saberListMP_t staffListH23  = { 98, 120, 5, 2, 0 };
static_assert( jkx::SaberHiltListMP( false, 0, 0 ).top == 98 && jkx::SaberHiltListMP( true, 0, 0 ).top == 92 &&
			   jkx::SaberHiltListMP( true, 1, 0 ).top == 162 );
static_assert( singleListH23.left == 307 && singleListH23.scrollbarX == 451 );
static_assert( singleListH23.Rows( ) == 7 && singleListH23.MaxScroll( ) == 3 && singleListH23.Reveal( ) == 3 );
static_assert( singleListH23.Thumb( ) == 115 && singleListH23.Drag( 193 ) == 3 && singleListH23.Drag( 97 ) == 0 );
static_assert( singleListH23.Index( 98 ) == -1 && singleListH23.Index( 115 ) == 0 && singleListH23.Index( 116 ) == 1 );
static_assert( singleListH23.Index( 207 ) == 6 && singleListH23.Index( 208 ) == -1 );
static_assert( secondListH23.Rows( ) == 3 && secondListH23.MaxScroll( ) == 7 && secondListH23.Reveal( ) == 0 );
static_assert( secondListH23.Index( 164 ) == 7 && secondListH23.Index( 205 ) == 9 && secondListH23.Index( 206 ) == -1 );
static_assert( secondListH23.Drag( 187 ) == 0 && secondListH23.Drag( 192 ) == 7 && secondListH23.Thumb( ) == 184 );
static_assert( staffListH23.MaxScroll( ) == 0 && staffListH23.Drag( 480 ) == 0 && staffListH23.Index( 180 ) == -1 );
static_assert( jkx::SaberTypeHitMP( 122, 114 ) == 0 && jkx::SaberTypeHitMP( 122, 129 ) == -1 &&
			   jkx::SaberTypeHitMP( 122, 130 ) == 1 && jkx::SaberTypeHitMP( 280, 160 ) == 2 );
static_assert( !jkx::SaberApplyHitMP( 266, 402 ) && jkx::SaberApplyHitMP( 375, 432 ) );
static_assert( jkx::SaberColorHitMP( 0, 123, 240 ) == 0 && jkx::SaberColorHitMP( 0, 146, 242 ) == -1 );
static_assert( jkx::SaberColorHitMP( 0, 147, 240 ) == -1 && jkx::SaberOutsideMP( 105, 41 ) );
static_assert( jkx::SaberColorHitMP( 1, 525, 262 ) == 5 && jkx::SaberColorHitMP( 1, 525, 263 ) == -1 );
static_assert( jkx::SaberSwatchMP( 0 ) == 4 && jkx::SaberSwatchMP( 3 ) == 5 && jkx::SaberSwatchMP( 5 ) == 0 );
static_assert( jkx::SaberOutsideMP( 104, 40 ) && !jkx::SaberOutsideMP( 106, 41 ) && jkx::SaberOutsideMP( 535, 100 ) );

constexpr bool SaberListNavigationH23( ) {
	using key	= jkx::saberListKey_t;
	auto single = singleListH23;
	if ( single.Navigate( key::Down, -1 ) || !single.Navigate( key::End, -1 ) || single.first != 3 ||
		 single.selected != 9 || !single.Navigate( key::Home, -1 ) || single.first != 0 || single.selected != 9 ) {
		return false;
	}
	// A mouse move highlights a row without selecting it. The next arrow
	// starts there, then keyboard navigation follows the feeder selection.
	if ( !single.Navigate( key::Down, 6 ) || single.selected != 7 || single.first != 1 ||
		 !single.Navigate( key::PageUp, -1 ) || single.selected != 0 || single.first != 0 ||
		 single.Navigate( key::Up, -1 ) ) {
		return false;
	}
	auto second = secondListH23;
	return second.Navigate( key::PageDown, 8 ) && second.selected == 9 && second.first == 7 &&
		   second.Navigate( key::PageUp, -1 ) && second.selected == 6 && second.first == 6 &&
		   !jkx::SaberHiltListMP( true, 1, 0 ).Navigate( key::Down, -1 );
}

static_assert( SaberListNavigationH23( ) );
}
