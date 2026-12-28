// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3/hud/MenuTransition.h"

constexpr bool CheckMenuTransitionsJK3( ) {
	jkx::menuItemTransition_t character( 355, 84, 300, 340 );
	character.Start( 52, 25, 84, 900, 1000, 20 );
	character.PaintRect( 100 );
	character.PaintRect( 120 );
	if ( character.width != 324 || character.other != 84 ) {
		return false;
	}
	character.PaintRect( 900 );
	if ( character.width != 348 ) {
		return false;
	}
	character.Start( 355, 25, 84, 300, 340, 20 );
	character.PaintRect( 901 );
	if ( character.width != 348 ) {
		return false;
	}
	for ( int i = 1; i <= 27; ++i ) {
		character.PaintRect( 900 + 21 * i );
	}
	if ( character.active || character.width != 300 || character.height != 340 || character.value != 355 ) {
		return false;
	}
	jkx::saberTransition_t popup( true );
	// onOpen only refreshes the hilts. The button action copies the
	// original popup screen position before the first interpolation.
	if ( popup.PrimaryY( 100 ) != -20 || popup.hilt.other != 0 ) {
		return false;
	}
	popup.Select( true, 0 );
	if ( popup.hilt.value != 21 || popup.hilt.other != 106 || popup.PrimaryY( 100 ) != 18.9f ||
		 popup.hilt.other != 95.4f || popup.PrimaryY( 120 ) != 18.9f || popup.PrimaryY( 900 ) != 18.9f - 2.1f ) {
		return false;
	}
	for ( int i = 1; i <= 10; ++i ) {
		popup.PrimaryY( 900 + 21 * i );
	}
	if ( popup.hilt.value != 0 || popup.hilt.other != 0 || popup.hilt.active ) {
		return false;
	}
	popup.Select( true, 1 );
	if ( popup.PrimaryY( 1200 ) != 41 - 61 / 5.f || popup.hilt.other != 106 - 106 / 5.f ) {
		return false;
	}
	jkx::saberTransition_t campaign( false );
	campaign.Select( false, 1 );
	campaign.middle.PaintRect( 100 );
	campaign.bottom.PaintRect( 100 );
	campaign.style.PaintRect( 100 );
	if ( campaign.middle.value != 44 / 5.f || campaign.bottom.value != 126 + 44 / 5.f ||
		 campaign.style.value != 198 - 198 / 5.f || campaign.style.other != 227 + 198 / 5.f ||
		 campaign.PrimaryY( 100 ) != -90 || campaign.PrimaryY( 121 ) != -100 ) {
		return false;
	}
	// Repeating a type recomputes steps from the latest painted position.
	campaign.Select( false, 1 );
	if ( campaign.PrimaryY( 130 ) != -100 || campaign.PrimaryY( 142 ) != -106 ) {
		return false;
	}
	campaign.Select( false, 2 );
	if ( campaign.PrimaryY( 163 ) != -106 + 26 / 10.f ) {
		return false;
	}
	campaign.RestoreCampaign( 1 );
	if ( campaign.PrimaryY( 200 ) != -130 || campaign.middle.value != 44 || campaign.bottom.value != 170 ||
		 campaign.style.value != 0 || campaign.style.other != 425 ) {
		return false;
	}
	jkx::menuTransition_t fade( 1 );
	return fade.Paint( 100, 0, 25, 20, .05f ) == .95f && fade.Paint( 125, 0, 25, 20, .05f ) == .95f &&
		   fade.Paint( 126, 1, 25, 20, .05f ) == 1;
}

static_assert( CheckMenuTransitionsJK3( ) );
