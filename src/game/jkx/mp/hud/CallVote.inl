static void ProposalScrollMP( const idVec4 &rect, bool drag ) {
	const int tab	 = controls.callTab;
	int		 &first	 = controls.first[ tab ];
	const int count	 = controls.ProposalCount( );
	const int limit	 = ProposalLimitMP( count );
	const int y		 = controls.y - int( rect.y );
	const int height = int( rect.w );
	const int thumb	 = ProposalThumbMP( 0, height, first, count );
	if ( drag ) {
		first = idMath::ClampInt( 0, limit, ( ( y - 25 ) * limit + ( height - 50 ) / 2 ) / ( height - 50 ) );
	} else if ( y >= thumb && y < thumb + 16 ) {
		controls.dragging = true;
	} else {
		const int amount = y < 17 || y >= height - 17 ? 1 : ProposalRows;
		first			 = idMath::ClampInt( 0, limit, first + ( y < thumb ? -amount : amount ) );
	}
}

// General submits immediately. The three selectors change only the
// local feeder until their own OK action runs.
static bool CallVoteInputMP( const char *op ) {
	const bool move	   = MenuEqual( op, "move" );
	const bool click   = MenuEqual( op, "click" );
	const bool reverse = MenuEqual( op, "rightclick" );
	const int  tab	   = controls.callTab;
	int		  &row	   = controls.row;
	int		  &choice  = controls.choice[ tab ];
	int		  &first   = controls.first[ tab ];
	const int  count   = controls.ProposalCount( );
	const int  list	   = tab == 2 ? 10 : 13;
	if ( MenuEqual( op, "enddrag" ) ) {
		controls.dragging = false;
		return true;
	}
	if ( move && controls.dragging && tab >= 2 ) {
		ProposalScrollMP( controls.page->GetVec4( va( "callvote%d_rect", list ) ), true );
		return true;
	}
	if ( move || click || reverse ) {
		controls.pointer = true;
		const idVec4 box = controls.page->GetVec4( "callvote_rect" );
		if ( click && !MenuRect( controls.x, controls.y, box.x, box.y, box.z, box.w ) ) {
			BackControls( );
			return false;
		}
		row = -1;
		for ( int i = 0; i < 15; ++i ) {
			if ( !ProposalControlMP( tab, i ) ) {
				continue;
			}
			const idVec4 rect = controls.page->GetVec4( va( "callvote%d_rect", i ) );
			if ( !MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
				continue;
			}
			row = i;
			if ( tab >= 2 && i == list && click ) {
				if ( controls.x >= rect.x + rect.z - 17 ) {
					ProposalScrollMP( rect, false );
				} else {
					const int offset = controls.y - int( rect.y ) - 3;
					const int index	 = first + offset / 15;
					if ( offset >= 0 && index < first + ProposalRows && index < count ) {
						choice = index;
					}
				}
			}
			break;
		}
		if ( move ) {
			return true;
		}
		if ( reverse && row != 7 ) {
			BackControls( );
			return true;
		}
	}
	const bool wheel	  = MenuEqual( op, "wheelup" ) || MenuEqual( op, "wheeldown" );
	const bool horizontal = MenuEqual( op, "previous" ) || MenuEqual( op, "next" );
	const bool previous	  = MenuEqual( op, "up" ) || MenuEqual( op, "previous" ) || MenuEqual( op, "wheelup" );
	const int  step		  = previous || reverse ? -1 : 1;
	if ( row == 7 && ( click || reverse || horizontal || MenuEqual( op, "enter" ) ) ) {
		if ( count ) {
			choice = StepControl( choice, step, count );
		}
		return true;
	}
	if ( wheel || horizontal || previous || MenuEqual( op, "down" ) ) {
		controls.pointer = false;
		if ( tab >= 2 && row == list && !horizontal && count ) {
			const int index = choice + step;
			if ( index >= 0 && index < count ) {
				choice = index;
				first  = idMath::ClampInt( Max( 0, index - ProposalRows + 1 ), index, first );
				return true;
			}
			if ( wheel ) {
				return true;
			}
		}
		do {
			row = StepControl( row, step, 15 );
		} while ( !ProposalControlMP( tab, row ) );
		return true;
	}
	if ( ( click || MenuEqual( op, "enter" ) ) && ProposalControlMP( tab, row ) ) {
		if ( row < 4 ) {
			controls.callTab = row;
		} else if ( row == list ) {
			if ( !click && count ) {
				++row;
			}
		} else if ( ProposalAction( row, choice ) ) {
			CloseControls( );
		}
	}
	return true;
}
