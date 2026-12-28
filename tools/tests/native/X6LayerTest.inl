// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/hud/Match.h"

static_assert( jkx::FadeColorMP( 0, 1000, 1 ) == 0.f );
static_assert( jkx::FadeColorMP( 500, 1000, 499 ) == 0.f );
static_assert( jkx::FadeColorMP( 500, 1000, 1300 ) == 1.f );
static_assert( jkx::FadeColorMP( 500, 1000, 1400 ) == .5f );
static_assert( jkx::FadeColorMP( 500, 1000, 1500 ) == 0.f );

static constexpr bool TestScoreLayersMP( ) {
	jkx::scoreDisplayMP_t board;
	board.Update( 100, true, true, false, true, false, false );
	board.Update( 110, true, false, false, true, false, false );
	board.Update( 309, true, false, false, true, false, false );
	if ( !board.visible || board.held ) {
		return false;
	}
	board.Update( 310, true, false, false, true, false, false );
	if ( board.visible ) {
		return false;
	}
	board.Update( 320, true, false, false, false, false, false );
	if ( !board.visible ) {
		return false;
	}
	board.Update( 330, true, false, false, true, false, false );
	if ( board.visible ) {
		return false;
	}
	board.Update( 340, true, true, false, false, true, true );
	board.Update( 350, true, false, false, false, true, true );
	if ( board.visible ) {
		return false;
	}
	board.Update( 360, true, true, false, true, false, false );
	board.Update( 370, false, true, false, true, false, false );
	board.Update( 380, true, false, false, true, false, false );
	return !board.visible && !board.scoreFadeTime;
}

static_assert( TestScoreLayersMP( ) );
