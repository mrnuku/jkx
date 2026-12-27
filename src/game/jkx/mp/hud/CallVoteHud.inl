static void BindCallVoteMP( const jkx::controls_t &state ) {
	const bool visible = state.popup == jkx::pausePopup_t::CALL_VOTE;
	state.document->SetStateBool( "callVote", visible );
	if ( !visible ) {
		return;
	}
	const int tab = state.callTab;
	state.document->SetStateFloat( "callTab", tab );
	state.document->SetStateFloat( "callFocus", state.row );
	state.document->SetStateBool( "callBorderExited", state.proposalExited );
	if ( tab >= 2 ) {
		const idVec4 rect  = state.page->GetVec4( tab == 2 ? "callvote10_rect" : "callvote13_rect" );
		const int	 count = state.ProposalCount( );
		state.document->SetStateFloat( "callRow", count ? state.choice[ tab ] - state.first[ tab ] : -1 );
		state.document->SetStateFloat(
			"callThumb", jkx::ProposalDrawThumbMP( int( rect.y ), int( rect.w ), state.first[ tab ], count, state.y,
												   state.dragging && !state.proposalCapture.step ) );
	}
}

static void DrawCallVoteMP( const jkx::controls_t &state, int time ) {
	const idDict &page	 = *state.page;
	const int	  tab	 = state.callTab;
	const int	  count	 = state.ProposalCount( );
	const int	  choice = state.choice[ tab ];
	for ( int i = 0; i < 16; ++i ) {
		if ( i != 15 && !jkx::ProposalRowMP( tab, i ) ) {
			continue;
		}
		const idStr	 slot	= va( "callvote%d", i );
		const idVec4 rect	= page.GetVec4( slot + "_rect" );
		const float	 x		= rect.x + page.GetFloat( slot + "_textalignx" );
		const float	 y		= rect.y + page.GetFloat( slot + "_textaligny" );
		const float	 bottom = rect.y + rect.w;
		const int	 face	= page.GetInt( slot + "_font" );
		const float	 scale	= page.GetFloat( slot + "_textscale" );
		const int	 align	= page.GetInt( slot + "_textalign" );
		// onOpen and each tab action recolor the whole grpbutton group
		// before setting the selected tab white. Focus temporarily pulses.
		idVec4 color = page.GetVec4( slot + "_forecolor", "1 1 1 1" );
		if ( i < 4 ) {
			color = i == tab ? colorWhite : state.academy ? idVec4( 1, .682f, 0, 1 ) : idVec4( .65f, .65f, 1, 1 );
		}
		if ( state.row == i && i != 10 && i != 13 ) {
			color = page.GetVec4( "callvote_focuscolor", "1 1 1 1" ) * jkx::MenuFocusPulse( time );
		}
		if ( i == 10 || i == 13 ) {
			const int first = state.first[ tab ];
			for ( int j = first; j < count && j < first + jkx::ProposalRows; ++j ) {
				const float	 top  = rect.y + 1 + ( j - first ) * 15 + ( state.academy ? -3 : 0 );
				const idStr &name = i == 10 ? state.proposalMapNames[ j ] : state.proposalPlayerNames[ j ];
				SetupTextMP( name, rect.x + 5, top, rect.z - 24, color, face, scale, 0, top, top + 15, false );
			}
			continue;
		}
		const char *label = common->GetLocalizedString( page.GetString( slot + "_text" ) );
		if ( i == 7 || i == 9 ) {
			const float width = align == 2 ? x - rect.x : Min( rect.z - 12, SetupLabelWidth( label, face ) * scale );
			SetupTextMP( label, x, y, width, color, face, scale, align, y, bottom, false );
			if ( choice >= 0 && choice < count ) {
				const float start = ( align == 2 ? x : x + width ) + 8;
				const char *value = i == 7 ? common->GetLocalizedString( page.GetString(
												 va( "about_type%d_text", state.proposalModes[ choice ] ) ) )
										   : state.proposalMapNames[ choice ].c_str( );
				SetupTextMP( value, start, y, rect.x + rect.z - start, color, face, scale, 0, y, bottom, false );
			}
		} else {
			SetupTextMP( label, x, y, rect.z, color, face, scale, align, y, bottom, false );
		}
	}
	const char *desc = page.GetString( va( "callvote%d_desc", state.row ) );
	if ( *desc ) {
		const float y = page.GetFloat( "callvote_descy" );
		SetupTextMP( common->GetLocalizedString( desc ), page.GetFloat( "callvote_descx" ), y, 360,
					 page.GetVec4( "callvote_desccolor" ), 2, page.GetFloat( "callvote_descscale" ),
					 page.GetInt( "callvote_descalignment" ), y, y + 24, false );
	}
}
