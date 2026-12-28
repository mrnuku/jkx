// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/hud/Text.h"

constexpr bool CheckClassicTextRuns( ) {
	jkx::classicTextRun_t run;
	run.Advance( 10 );
	run.Advance( 9 );
	if ( !run.Break( '\r', 18 ) || run.pen != 19 || run.lineTop != 0 ) {
		return false;
	}
	if ( !run.Break( '\n', 18 ) || run.pen != 0 || run.lineTop != 18 || run.widest != 19 ) {
		return false;
	}
	run.Advance( 8 );
	run.Break( '\n', 18 );
	run.Break( '\n', 18 );
	if ( run.Break( 'A', 18 ) || run.lineTop != 54 || run.pen != 0 || run.widest != 19 ) {
		return false;
	}
	run.Advance( 21 );
	return run.widest == 21 && run.pen == 21;
}

static_assert( CheckClassicTextRuns( ) );
static_assert( jkx::EditLabelGap( false, false ) == 8 && jkx::EditLabelGap( true, false ) == 0 &&
			   jkx::EditLabelGap( true, true ) == 8 );
static_assert( jkx::LocalizedLabelAdvance( 0, 20 ) == 0 && jkx::LocalizedLabelAdvance( 26, 15 ) == 30 &&
			   jkx::LocalizedLabelAdvance( 26, 20 ) == 40 );
