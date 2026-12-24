#include "../../../src/game/jkx/hud/MenuTransition.h"

constexpr bool CheckMenuTransitionsJK3( ) {
	jkx::saberTransition_t popup( true );
	if ( popup.PrimaryY( 100, true, false ) != -18 || popup.PrimaryY( 120, true, false ) != -18 ||
		 popup.PrimaryY( 900, true, false ) != -16 ) {
		return false;
	}
	jkx::saberTransition_t campaign( false );
	if ( campaign.PrimaryY( 100, false, true ) != -90 || campaign.PrimaryY( 121, false, true ) != -100 ||
		 campaign.PrimaryY( 130, false, false ) != -100 || campaign.PrimaryY( 142, false, false ) != -98 ) {
		return false;
	}
	jkx::menuTransition_t fade( 1 );
	if ( fade.Paint( 100, 0, 25, 20, .05f ) != .95f || fade.Paint( 125, 0, 25, 20, .05f ) != .95f ||
		 fade.Paint( 126, 1, 25, 20, .05f ) != 1 ) {
		return false;
	}
	// Five 0.8-pixel increments can land just short. Item_Paint then
	// snaps to the target on its first overshoot.
	for ( int i = 1; i <= 6; ++i ) {
		popup.PrimaryY( 900 + 21 * i, true, true );
	}
	return popup.hilt.value == -20;
}

static_assert( CheckMenuTransitionsJK3( ) );
