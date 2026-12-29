// Copyright (C) 2026 JKX
#include "CreditTiming.h"

namespace jkx {
static void CreditText( idUserInterface &gui, int &line, const char *text, int side, float y ) {
	if ( !text || !*text )
		return;
	gui.SetStateString( va( "line%d", line ), text );
	gui.SetStateInt( va( "side%d", line ), side );
	gui.SetStateFloat( va( "top%d", line ), y );
	++line;
}

// The front end runs on presentation time. Campaigns supply game time
// and own the final movie, music and disconnect independently.
static bool PublishCreditRoll( idUserInterface &output, const idDict &data, int elapsed, float size, int extent ) {
	const int card	= elapsed / 4000;
	const int cards = data.GetInt( "cards" );

	// Two columns and at most 48 visible rows at the minimum HUD scale.
	const int height = Max( 11, int( 1.5f * size ) );
	int		  line	 = 0;
	output.SetStateFloat( "size", size );
	output.SetStateFloat( "alpha", card < cards ? jkx::CreditAlpha( elapsed % 4000 ) : 1.f );
	if ( card < cards ) {
		const int count = data.GetInt( va( "count%d", card ) );

		const int top = ( extent - ( count + 2 ) * height ) / 2;
		CreditText( output, line, data.GetString( va( "card%d", card ) ), 0, top );
		for ( int i = 0; i < count; ++i ) {
			CreditText( output, line, data.GetString( va( "card%d_%d", card, i ) ), 0, top + ( i + 2 ) * height );
		}
	} else {
		// CG_Credits_Draw gives each line fifteen seconds to cross the screen.
		const int top  = extent - jkx::CreditScroll( elapsed - cards * 4000 );
		const int rows = data.GetInt( "rows" );
		for ( int i = Max( 0, -top / height ); i < rows && top + i * height < extent; ++i ) {
			const int y = top + i * height;
			CreditText( output, line, data.GetString( va( "row%d", i ) ), 0, y );
			CreditText( output, line, data.GetString( va( "left%d", i ) ), -1, y );
			CreditText( output, line, data.GetString( va( "right%d", i ) ), 1, y );
		}
		if ( top + rows * height < 0 ) {
			output.SetStateInt( "lines", 0 );
			return false;
		}
	}
	output.SetStateInt( "lines", line );
	return true;
}
}
