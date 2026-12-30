// Copyright (C) 2026 JKX
static void ProposalFrameMP( ) {
	const int tab = controls.callTab;
	if ( tab == 3 && gameLocal.realClientTime > controls.proposalRefresh && ProposalAvailable( ) ) {
		ProposalPlayersMP( true );
	}
	listCapture_t &capture = controls.proposalCapture;
	if ( tab < 2 || !controls.dragging || !capture.step || !capture.Repeat( gameLocal.realClientTime ) ) {
		return;
	}
	const idVec4 rect = controls.page->GetVec4( tab == 2 ? "callvote10_rect" : "callvote13_rect" );
	if ( MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
		int &first = controls.first[ tab ];
		first	   = idMath::ClampInt( 0, ProposalLimitMP( controls.ProposalCount( ) ), first + capture.step );
	}
}

static void ProposalFocusMP( int next ) {
	if ( ProposalEnterMP( next, controls.row, controls.proposalHover, controls.proposalExited ) ) {
		ArenaMenuSoundMP( "menuroam" );
	}
}

static void ProposalScrollMP( const idVec4 &rect, bool drag ) {
	const int tab	 = controls.callTab;
	int		 &first	 = controls.first[ tab ];
	const int count	 = controls.ProposalCount( );
	const int limit	 = ProposalLimitMP( count );
	const int y		 = controls.y - int( rect.y );
	const int height = int( rect.w );
	const int thumb	 = ProposalThumbMP( 0, height, first, count );
	if ( drag ) {
		if ( !controls.proposalCapture.step ) {
			first = ProposalDragMP( y, height, count );
		}
	} else if ( y > thumb && y < thumb + 16 ) {
		controls.proposalCapture.Begin( 0, y, gameLocal.realClientTime );
		controls.dragging = true;
	} else {
		const int step = ProposalScrollStepMP( y, height, thumb );
		first		   = idMath::ClampInt( 0, limit, first + step );
		if ( step == 1 || step == -1 ) {
			controls.proposalCapture.Begin( step, y, gameLocal.realClientTime );
			controls.dragging = true;
		}
	}
}

// General submits immediately. The three selectors change only the
// local feeder until their own OK action runs.
static bool CallVoteInputMP( const char *op, bool control ) {
	const bool move	   = MenuEqual( op, "move" );
	const bool click   = MenuEqual( op, "click" );
	const bool reverse = MenuEqual( op, "rightclick" );
	const bool middle  = MenuEqual( op, "middleclick" );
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
	if ( !move ) {
		controls.dragging = false;
	}
	if ( move || click || reverse || middle ) {
		controls.pointer = true;
		const idVec4 box = controls.page->GetVec4( "callvote_rect" );
		if ( click && !MenuRect( controls.x, controls.y, box.x, box.y, box.z, box.w ) ) {
			BackControls( );
			return false;
		}
		int hit = -1;
		for ( int i = 0; i < 15; ++i ) {
			if ( !controls.ProposalEnabled( i ) ) {
				continue;
			}
			const idVec4 rect = controls.page->GetVec4( va( "callvote%d_rect", i ) );
			if ( !MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
				continue;
			}
			hit = i;
			break;
		}
		ProposalFocusMP( hit );
		// A mouse click in a gap must not dispatch the retained keyboard action.
		if ( hit < 0 ) {
			if ( reverse ) {
				BackControls( );
			}
			return true;
		}
		if ( tab >= 2 && row == list && ( click || reverse || middle ) ) {
			const idVec4 rect = controls.page->GetVec4( va( "callvote%d_rect", list ) );
			if ( middle ) {
				const int thumb = ProposalThumbMP( int( rect.y ), int( rect.w ), first, count );
				if ( MenuRect( controls.x, controls.y, rect.x + rect.z - 16, thumb, 16, 16 ) ) {
					ProposalScrollMP( rect, false );
				}
				return true;
			}
			if ( controls.x > rect.x + rect.z - 16 ) {
				ProposalScrollMP( rect, false );
			} else if ( controls.x < rect.x + rect.z - 16 ) {
				const int index = ProposalHitMP( controls.y - int( rect.y ), first, count );
				if ( index >= 0 ) {
					choice = index;
				}
			}
			ArenaMenuSoundMP( "button1" );
			return true;
		}
		if ( move || middle ) {
			return true;
		}
		if ( reverse && row != 7 && ( row < 0 || row >= 4 ) ) {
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
	const bool down = MenuEqual( op, "down" );
	const bool edge = MenuEqual( op, "home" ) || MenuEqual( op, "end" );
	const bool page = MenuEqual( op, "pageup" ) || MenuEqual( op, "pagedown" );
	// MouseExit clears hover, but leaves the feeder's keyboard focus.
	if ( tab >= 2 && ( wheel ? controls.proposalHover : row ) == list && !horizontal &&
		 ( wheel || previous || down || edge || page ) ) {
		const idVec4		rect		  = controls.page->GetVec4( va( "callvote%d_rect", list ) );
		const int			height		  = int( rect.w );
		const int			direction	  = previous || MenuEqual( op, "home" ) || MenuEqual( op, "pageup" ) ? -1 : 1;
		const proposalKey_t key			  = edge	? proposalKey_t::EDGE
											: page	? proposalKey_t::PAGE
											: wheel ? proposalKey_t::WHEEL
													: proposalKey_t::ARROW;
		const int			stepSize	  = wheel && controls.academy && control ? 5 : 1;
		const int			previousFirst = first;
		// MouseEnter changes listPtr->cursorPos, not the proposal. Resolve
		// that cursor only when a key actually selects a feeder entry.
		if ( controls.pointer && !edge && !wheel && controls.x > rect.x && controls.x < rect.x + rect.z - 16 ) {
			const int hit = ProposalHitMP( controls.y - int( rect.y ), first, count );
			if ( hit >= 0 ) {
				choice = hit;
			}
		}
		NavigateProposalMP( key, direction * stepSize, height, count, choice, first );
		if ( !wheel || first == previousFirst + direction * stepSize ) {
			ArenaMenuSoundMP( "button1" );
		}
		controls.pointer = wheel && controls.pointer;
		return true;
	}
	if ( wheel || horizontal || previous || down || MenuEqual( op, "tab" ) ) {
		controls.pointer = false;
		int next		 = row;
		do {
			next = StepControl( next, step, 15 );
		} while ( !controls.ProposalEnabled( next ) );
		ProposalFocusMP( next );
		return true;
	}
	if ( ( click || reverse || MenuEqual( op, "enter" ) ) && controls.ProposalEnabled( row ) ) {
		ArenaMenuSoundMP( "button1" );
		if ( row < 4 ) {
			controls.callTab = row;
		} else if ( row != list && ProposalAction( row, choice ) ) {
			CloseControls( );
		}
	}
	return true;
}
