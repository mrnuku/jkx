// Copyright (C) 2026 JKX
// The PC campaign sets focus to Resume on open. The arena only
// overlays the strip, leaving play and the network clock running.
static int PauseItem( int column ) {
	if ( !controls.multiplayer && controls.quit && column >= 6 ) {
		return QuitFirst + column - 6;
	}
	return PauseRow( column, controls.academy, controls.multiplayer, controls.siege );
}

// Both MP menus gate Restart Match on cl_currentServerAddress being
// Localhost. Check the actual listen server again at confirmation.
static bool CanRestartMatch( ) {
	return gameLocal.isMultiplayer && gameLocal.isServer && !gameLocal.isClient && !gameLocal.mpGame.IsManagedMatch( );
}

static leaveAction_t ExitAction( int row ) {
	return controls.multiplayer ? LeaveAction( row, controls.quit, CanRestartMatch( ) )
								: QuitAction( row, controls.quit );
}

static void SelectExit( int row ) {
	const leaveAction_t action = ExitAction( row );
	if ( action == leaveAction_t::NONE ) {
		return;
	}
	if ( action == leaveAction_t::CONFIRM ) {
		controls.quit = QuitPhase( row, controls.multiplayer );
		controls.row  = QuitFirst + QuitCancel( controls.quit, controls.multiplayer );
		return;
	}
	if ( action == leaveAction_t::BACK ) {
		controls.row  = QuitFirst + ( controls.multiplayer ? controls.quit - 2 : int( controls.quit == 4 ) );
		controls.quit = 1;
		return;
	}
	// Release the document before the native session can discard the map.
	CloseControls( );
	if ( action == leaveAction_t::DISCONNECT ) {
		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "disconnect\n" );
	} else if ( action == leaveAction_t::RESTART ) {
		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "serverMapRestart\n" );
	} else if ( action == leaveAction_t::QUIT ) {
		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "quit\n" );
	}
}

bool PauseAvailable( int row ) {
	if ( row >= QuitFirst ) {
		return ExitAction( row - QuitFirst ) != leaveAction_t::NONE;
	}
	if ( !controls.multiplayer && controls.quit && row == 4 ) {
		return false;
	}
	if ( row < 0 || row >= controls.page->GetInt( "pause_count" ) ) {
		return false;
	}
	if ( controls.multiplayer ) {
		return PauseArenaAvailable( row );
	}
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	// Outcast offers Escape on death so the player can load a different save.
	if ( row == 1 && !controls.academy && player && player->health <= 0 && !gameLocal.inCinematic &&
		 !gameLocal.GetCamera( ) ) {
		return true;
	}
	return row > 1 || ( player && player->CanChangeCampaignMap( ) );
}

static bool BindPauseArt( bool rules = false ) {
	const char				*title		= controls.academy ? "jk3" : "jk2";
	static const char *const arenaArt[] = { "menu_top_mp", "scrollbar_thumb", "menu3r" };
	const int				 count = controls.multiplayer ? int( sizeof( arenaArt ) / sizeof( arenaArt[ 0 ] ) ) : 1;
	// OpenControls already bound the animated button for every page.
	for ( int i = 1; i < count + ( rules && !controls.academy ? 1 : 0 ); ++i ) {
		const char		 *name	= arenaArt[ i - 1 ];
		const idMaterial *image = declManager->FindMaterial( va( "%s/controls/%s", title, name ), false );
		if ( !image || image->GetState( ) == DS_DEFAULTED || !image->ImageName( ) || !*image->ImageName( ) ) {
			return false;
		}
		controls.document->SetStateString(
			name, image->GetNumStages( ) > 1 ? va( "q4-decl/%s/controls/%s", title, name ) : image->ImageName( ) );
	}
	return true;
}

bool OpenPause( ) {
	if ( !jkxClassicHud::ClassicHudActive( ) || controls.document ) {
		return false;
	}
	OpenControls( );
	if ( !controls.document ) {
		return false;
	}
	const int count = controls.multiplayer ? ( controls.academy ? 12 : 9 ) : 6;
	if ( ( controls.multiplayer &&
		   ( controls.page->GetInt( "about_count" ) != 11 || controls.page->GetInt( "vote_count" ) != 2 ) ) ||
		 controls.page->GetInt( "pause_count" ) != count ||
		 controls.page->GetInt( "quit_count" ) != ( controls.multiplayer ? 12 : 9 ) ) {
		CloseControls( );
		return false;
	}
	if ( !BindPauseArt( ) ) {
		CloseControls( );
		return false;
	}
	controls.pause	= true;
	controls.parent = true;
	controls.siege	= PauseSiege( );
	controls.row	= controls.multiplayer ? -1 : 5;
	ControlFocusCue( -1, controls.row );
	return true;
}

#include "Setup.inl"

static void BackControls( ) {
	if ( controls.setup.driver ) {
		CloseDriver( true );
		return;
	}
	if ( controls.setup.page ) {
		SetupEscape( );
		return;
	}
	if ( controls.storage.page ) {
		if ( controls.storage.confirm ) {
			controls.storage.confirm = false;
			controls.storage.yes	 = false;
			return;
		}
		CloseControls( );
		return;
	}
	if ( controls.popup != pausePopup_t::CLOSED ) {
		controls.row	  = controls.popup == pausePopup_t::CALL_VOTE ? 7
							: controls.popup == pausePopup_t::VOTE	  ? 6
							: controls.popup == pausePopup_t::JOIN	  ? 1
																	  : 0;
		controls.dragging = false;
		controls.popup = pausePopup_t::CLOSED;
		return;
	}
	if ( controls.quit ) {
		controls.quit = 0;
		controls.row  = controls.multiplayer ? 8 : 5;
		return;
	}
	if ( !controls.parent || controls.pause ) {
		CloseControls( );
		return;
	}
	controls.dragging = false;
	controls.pause	  = true;
	controls.row	  = controls.multiplayer ? 4 : 5;
}

static int PauseHit( ) {
	if ( controls.quit ) {
		const int count = controls.page->GetInt( "quit_count" );
		for ( int i = 0; i < count; ++i ) {
			if ( !PauseAvailable( QuitFirst + i ) ) {
				continue;
			}
			const idVec4 rect = controls.page->GetVec4( va( "quit%d_rect", i ) );
			if ( MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
				return QuitFirst + i;
			}
		}
		if ( controls.multiplayer ) {
			return -1;
		}
	}
	for ( int i = 0; i < ( controls.multiplayer ? 9 : 6 ); ++i ) {
		const int	 row  = PauseItem( i );
		const idVec4 rect = controls.page->GetVec4( va( "pause%d_rect", row ) );
		if ( MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
			return PauseAvailable( row ) ? row : -1;
		}
	}
	return -1;
}

#include "../sp/hud/Storage.inl"
#include "../mp/hud/CallVote.inl"

// About is entirely decorative. Vote has no default choice. A click
// outside either window closes it before the underlying strip sees it.
static bool PausePopupInputMP( const char *op ) {
	const bool move	 = MenuEqual( op, "move" );
	const bool click = MenuEqual( op, "click" );
	const bool vote	 = controls.popup == pausePopup_t::VOTE;
	const bool join	 = controls.popup == pausePopup_t::JOIN;
	const int  count = join ? controls.page->GetInt( "join_count" ) : vote ? 2 : 0;
	if ( move || click ) {
		controls.pointer	= true;
		const idVec4 bounds = controls.page->GetVec4( join ? "join_rect" : vote ? "vote_rect" : "about_rect" );
		if ( click && !MenuRect( controls.x, controls.y, bounds.x, bounds.y, bounds.z, bounds.w ) ) {
			BackControls( );
			return false;
		}
		int hit = -1;
		for ( int i = 0; i < count; ++i ) {
			const idVec4 rect = controls.page->GetVec4( va( join ? "join%d_rect" : "vote%d_rect", i ) );
			if ( ( !join || controls.JoinVisible( i ) ) &&
				 MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
				hit = i;
				break;
			}
		}
		if ( join ) {
			// mouseExit hides the named button without clearing key focus.
			controls.joinHover = hit;
			if ( hit < 0 ) {
				return true;
			}
			ControlFocusCue( controls.row, hit );
		}
		controls.row = hit;
	}
	if ( !count || move ) {
		return true;
	}
	const bool previous = MenuEqual( op, "up" ) || MenuEqual( op, "previous" ) || MenuEqual( op, "wheelup" );
	if ( previous || MenuEqual( op, "next" ) || MenuEqual( op, "down" ) || MenuEqual( op, "wheeldown" ) ) {
		controls.pointer = false;
		if ( join ) {
			int row = controls.row;
			for ( int i = 0; i < count; ++i ) {
				row = StepControl( row, previous ? -1 : 1, count );
				if ( controls.JoinVisible( row ) ) {
					ControlFocusCue( controls.row, row );
					controls.row = controls.joinHover = row;
					break;
				}
			}
			return true;
		}
		controls.row	 = BallotRowMP( controls.row, previous ? -1 : 1 );
	} else if ( join ) {
		if ( ( click || MenuEqual( op, "enter" ) ) && controls.JoinVisible( controls.row ) ) {
			const char *command =
				JoinRequestMP( controls.page->GetString( va( "join%d_command", controls.row ) ), controls.academy );
			if ( command ) {
				SetupCue( va( "join%d_sound", controls.row ) );
				cmdSystem->BufferCommandText( CMD_EXEC_NOW, command );
				CloseControls( );
			}
		}
	} else if ( ( click || MenuEqual( op, "enter" ) ) && BallotRowMP( controls.row, 0 ) >= 0 ) {
		const int row = controls.row;
		SetupCue( va( "vote%d_sound", row ) );
		CloseControls( );
		BallotAction( row );
	}
	return true;
}

static void PauseInput( const char *op, bool control ) {
	if ( controls.setup.page && SetupInput( op ) ) {
		return;
	}
	if ( controls.storage.page && StorageInput( op ) ) {
		return;
	}
	if ( controls.popup == pausePopup_t::CALL_VOTE && CallVoteInputMP( op, control ) ) {
		return;
	}
	if ( MenuEqual( op, "rightclick" ) ) {
		BackControls( );
		return;
	}
	if ( controls.popup != pausePopup_t::CLOSED && PausePopupInputMP( op ) ) {
		return;
	}
	const bool move	 = MenuEqual( op, "move" );
	const bool click = MenuEqual( op, "click" );
	if ( move || click ) {
		controls.pointer = true;
		// Arena Menu_HandleOOBClick closes the popup and lets the bar
		// beneath it process the same click. Never forward a confirmation.
		if ( click && controls.quit && controls.multiplayer ) {
			const idVec4 rect = controls.page->GetVec4( "quit_rect" );
			if ( !MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
				BackControls( );
			}
		}
		const int hit = PauseHit( );
		if ( move ) {
			ControlFocusCue( controls.row, hit );
			controls.row = hit;
			return;
		}
		controls.row = hit;
	}
	const bool previous = MenuEqual( op, "up" ) || MenuEqual( op, "previous" ) || MenuEqual( op, "wheelup" );
	if ( previous || MenuEqual( op, "next" ) || MenuEqual( op, "down" ) || MenuEqual( op, "wheeldown" ) ) {
		controls.pointer = false;
		if ( controls.quit && controls.multiplayer ) {
			const int next =
				StepLeave( controls.row - QuitFirst, previous ? -1 : 1, controls.quit, CanRestartMatch( ) );
			ControlFocusCue( controls.row, next < 0 ? -1 : QuitFirst + next );
			controls.row = next < 0 ? -1 : QuitFirst + next;
			return;
		}
		const int count	 = controls.multiplayer ? 9 : controls.quit ? 12 : 6;
		int		  column = -1;
		for ( int i = 0; i < count; ++i ) {
			if ( PauseItem( i ) == controls.row ) {
				column = i;
			}
		}
		for ( int i = 0; i < count; ++i ) {
			column = StepControl( column, previous ? -1 : 1, count );
			if ( PauseAvailable( PauseItem( column ) ) ) {
				ControlFocusCue( controls.row, PauseItem( column ) );
				controls.row = PauseItem( column );
				break;
			}
		}
		return;
	}
	const int row = controls.row;
	if ( ( !click && !MenuEqual( op, "enter" ) ) || !PauseAvailable( row ) ) {
		return;
	}
	SetupCue( row >= QuitFirst ? va( "quit%d_sound", row - QuitFirst ) : va( "pause%d_sound", row ) );
	ActivatePause( row );
}

static void OpenSessionSetup( ) {
	const int title = controls.academy ? 3 : 2;
	CloseControls( );
	cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "classicHost settings %d", title ) );
}

static void ActivatePause( int row ) {
	if ( !PauseAvailable( row ) ) {
		return;
	}
	if ( row >= QuitFirst ) {
		SelectExit( row - QuitFirst );
		return;
	}
	const bool arena = controls.multiplayer;
	if ( arena && row == 7 ) {
		controls.popup	 = pausePopup_t::CALL_VOTE;
		controls.callTab = 0;
		controls.row	 = 0;
		for ( int i = 0; i < 4; ++i ) {
			controls.choice[ i ] = 0;
			controls.first[ i ]	 = 0;
		}
		LoadProposal( );
		return;
	}
	if ( arena && ( row == 0 || row == 1 || row == 6 ) ) {
		controls.popup	   = row == 0 ? pausePopup_t::ABOUT : row == 1 ? pausePopup_t::JOIN : pausePopup_t::VOTE;
		controls.joinHover = -1;
		controls.row   = -1;
		return;
	}
	if ( !arena && row < 2 ) {
		OpenStorage( row + 1 );
		return;
	}
	if ( row == ( arena ? 8 : 4 ) ) {
		controls.quit = 1;
		controls.row  = QuitFirst;
		return;
	}
	controls.quit = 0;
	if ( row == ( arena ? 4 : 2 ) ) {
		controls.pause = false;
		controls.group		  = InitialControlTab( controls.academy );
		controls.movementFade = menuTransition_t( );
		controls.row   = 0;
		return;
	}
	if ( row == ( arena ? 5 : 3 ) ) {
		OpenSessionSetup( );
		return;
	}
	CloseControls( );
	if ( arena ) {
		PauseArenaAction( row );
	}
}
