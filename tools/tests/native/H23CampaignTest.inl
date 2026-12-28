// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/hud/MenuFocus.h"

// Tab changes the focused button, not the chosen hilt or colour.
constexpr bool CampaignSaberTabOrder( ) {
	int row = 0;
	if ( jkx::SaberTabJK3( row, 0, 2, 1, false ) != 1 || row != 0 ) {
		return false;
	}
	if ( jkx::SaberTabJK3( row, 2, 2, 1, false ) != 0 || row != 1 ) {
		return false;
	}
	row = 3;
	if ( jkx::SaberTabJK3( row, 4, 2, 1, false ) != 0 || row != 4 ) {
		return false;
	}
	if ( jkx::SaberTabJK3( row, 0, 2, 1, true ) != 4 || row != 3 ) {
		return false;
	}
	if ( jkx::SaberTabJK3( row, 4, 2, 1, true ) != 3 || row != 3 ) {
		return false;
	}
	row = 3;
	if ( jkx::SaberTabJK3( row, 4, 1, 0, false ) != 0 || row != 6 ) {
		return false;
	}
	if ( jkx::SaberTabJK3( row, 0, 1, 0, true ) != 4 || row != 3 ) {
		return false;
	}
	row = 3;
	if ( jkx::SaberTabJK3( row, 4, 0, 2, false ) != 0 || row != 6 ) {
		return false;
	}
	return jkx::SaberTabJK3( row, 0, 0, 2, false ) == 0 && row == 1;
}

static_assert( CampaignSaberTabOrder( ) );
static_assert( jkx::SaberFocusJK3( 275, 200, 2, 0 ) == -1 );
static_assert( jkx::SaberFocusJK3( 50, 149, 2, 1 ) == -1 );
static_assert( jkx::SaberFocusJK3( 250, 151, 2, 1 ) == -1 );
static_assert( jkx::SaberFocusJK3( 250, 153, 2, 1 ) == 2 );
static_assert( jkx::SaberFocusJK3( 250, 153, 2, 2 ) == -1 );
static_assert( jkx::SaberButtonJK3( 0, 60, 180 ) == 2 );
static_assert( jkx::SaberButtonJK3( 3, 516, 130 ) == 2 );
static_assert( jkx::SaberButtonJK3( 4, 590, 175 ) == 4 );
static_assert( jkx::SaberWheelJK3( 1 ) && jkx::SaberWheelJK3( 2 ) );
static_assert( !jkx::SaberWheelJK3( 0 ) && !jkx::SaberWheelJK3( 4 ) && !jkx::SaberWheelJK3( 6 ) );
