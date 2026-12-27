// The PC campaign sets focus to Resume on open. The arena only
// overlays the strip, leaving play and the network clock running.
static int PauseItem( int column ) {
	return PauseRow( column, controls.academy, controls.multiplayer, controls.siege );
}

bool PauseAvailable( int row ) {
	if ( row < 0 || row >= controls.page->GetInt( "pause_count" ) ) {
		return false;
	}
	if ( controls.multiplayer ) {
		return PauseArenaAvailable( row );
	}
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	return row > 1 || ( player && player->CanChangeCampaignMap( ) );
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
	if ( controls.page->GetInt( "pause_count" ) != count ) {
		CloseControls( );
		return false;
	}
	const char *title = controls.academy ? "jk3" : "jk2";
	for ( int i = 0; i < ( controls.multiplayer ? 2 : 1 ); ++i ) {
		const char		 *name	= i ? "menu_top_mp" : "menu_buttonback";
		const idMaterial *image = declManager->FindMaterial( va( "%s/controls/%s", title, name ), false );
		if ( !image || image->GetState( ) == DS_DEFAULTED || !image->ImageName( ) || !*image->ImageName( ) ) {
			CloseControls( );
			return false;
		}
		controls.document->SetStateString( name, image->ImageName( ) );
	}
	controls.pause	= true;
	controls.parent = true;
	controls.siege	= PauseSiege( );
	controls.row	= controls.multiplayer ? -1 : 5;
	return true;
}

static void BackControls( ) {
	if ( !controls.parent || controls.pause ) {
		CloseControls( );
		return;
	}
	controls.dragging = false;
	controls.pause	  = true;
	controls.row	  = controls.multiplayer ? 4 : 5;
}

static int PauseHit( ) {
	for ( int i = 0; i < ( controls.multiplayer ? 9 : 6 ); ++i ) {
		const int	 row  = PauseItem( i );
		const idVec4 rect = controls.page->GetVec4( va( "pause%d_rect", row ) );
		if ( MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
			return PauseAvailable( row ) ? row : -1;
		}
	}
	return -1;
}

static void PauseInput( const char *op ) {
	if ( MenuEqual( op, "rightclick" ) ) {
		CloseControls( );
		return;
	}
	const bool move	 = MenuEqual( op, "move" );
	const bool click = MenuEqual( op, "click" );
	if ( move || click ) {
		controls.pointer = true;
		controls.row	 = PauseHit( );
		if ( move ) {
			return;
		}
	}
	const bool previous = MenuEqual( op, "up" ) || MenuEqual( op, "previous" ) || MenuEqual( op, "wheelup" );
	if ( previous || MenuEqual( op, "next" ) || MenuEqual( op, "down" ) || MenuEqual( op, "wheeldown" ) ) {
		const int count	 = controls.multiplayer ? 9 : 6;
		int		  column = -1;
		for ( int i = 0; i < count; ++i ) {
			if ( PauseItem( i ) == controls.row ) {
				column = i;
			}
		}
		controls.pointer = false;
		for ( int i = 0; i < count; ++i ) {
			column = StepControl( column, previous ? -1 : 1, count );
			if ( PauseAvailable( PauseItem( column ) ) ) {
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
	const bool arena = controls.multiplayer;
	if ( row == ( arena ? 4 : 2 ) ) {
		controls.pause = false;
		controls.group = 0;
		controls.row   = 0;
		return;
	}
	CloseControls( );
	if ( arena ) {
		if ( row == 5 || row == 8 ) {
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, "classicHost" );
		} else {
			PauseArenaAction( row );
		}
	} else if ( row == 0 || row == 1 ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, row == 0 ? "uiMenu ingameSaveMenu" : "uiMenu ingameLoadMenu" );
	} else if ( row == 3 || row == 4 ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, row == 3 ? "classicHost settings" : "classicHost" );
	}
}
