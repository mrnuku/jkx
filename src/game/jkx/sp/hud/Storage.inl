// Included by the Classic pause controller. Keep save handles opaque
// across the DLL boundary and let the session validate them again.
static void StorageEditing( bool active ) {
	controls.storage.editing = active;
	ui_classicControls.SetInteger( active ? -2 : -1 );
}

static void SelectStorage( int index ) {
	storagePage_t &state = controls.storage;
	state.selection		 = index;
	if ( !controls.academy ) {
		// UI_HandleLoadSelection fills ui_gameDesc only in Outcast.
		state.description = state.Selected( ) ? state.slots[ index ].label : "";
		state.caret		  = state.description.Length( );
	}
	if ( !state.Selected( ) ) {
		return;
	}
	storageSlot_t &slot = state.slots[ index ];
	if ( !controls.academy && !slot.preview.IsEmpty( ) ) {
		return;
	}
	const char		 *title = controls.academy ? "jk3" : "jk2";
	const idMaterial *image =
		slot.map.IsEmpty( )
			? NULL
			: declManager->FindMaterial( va( "%s/controls/levelshots/%s", title, slot.map.c_str( ) ), false );
	if ( !image || image->GetState( ) == DS_DEFAULTED ) {
		image = declManager->FindMaterial( va( "%s/controls/unknownmap", title ), false );
	}
	if ( image && image->GetState( ) != DS_DEFAULTED && image->ImageName( ) ) {
		slot.preview = image->ImageName( );
	}
}

static void ReadStorage( ) {
	storagePage_t &state = controls.storage;
	state.lastRow		 = -1;
	state.confirm		 = false;
	state.yes			 = false;
	state.slots.Clear( );
	state.automatic = storageSlot_t{ };
	cmdSystem->BufferCommandText( CMD_EXEC_NOW, "classicSlots list" );
	// After deleting the last entry Raven moves the highlight to its
	// predecessor. The first open has no selected save.
	state.first = Min( state.first, StorageLimit( state.slots.Num( ), controls.academy ) );
	SelectStorage( Min( state.selection, state.slots.Num( ) - 1 ) );
}

static void OpenStorage( int page ) {
	if ( controls.multiplayer || !PauseAvailable( page - 1 ) ||
		 !controls.page->GetInt( page == 1 ? "save_count" : "load_count" ) ) {
		return;
	}
	const char *images[] = { "menu_blendbox2", "scrollbar", "scrollbar_arrow_up_a", "scrollbar_arrow_dwn_a",
							 "scrollbar_thumb" };
	for ( const char *name : images ) {
		const idMaterial *image =
			declManager->FindMaterial( va( "%s/controls/%s", controls.academy ? "jk3" : "jk2", name ), false );
		if ( !image || image->GetState( ) == DS_DEFAULTED || !image->ImageName( ) ) {
			common->Warning( "Missing Classic storage image %s", name );
			return;
		}
		controls.document->SetStateString( name, image->ImageName( ) );
	}
	controls.storage		   = storagePage_t{ };
	controls.storage.page	   = page;
	controls.storage.selection = -1;
	controls.dragging		   = false;
	controls.quit			   = 0;
	StorageEditing( controls.academy && page == 1 );
	controls.row = StorageFirst + ( controls.storage.editing ? 1 : 2 );
	ReadStorage( );
}

static bool StorageCommand( const idCmdArgs &args ) {
	storagePage_t &state = controls.storage;
	const char	  *op	 = args.Argv( 1 );
	if ( MenuEqual( op, "slot" ) && args.Argc( ) == 10 ) {
		storageSlot_t slot;
		slot.name	  = args.Argv( 2 );
		slot.label	  = args.Argv( 3 );
		slot.date	  = args.Argv( 4 );
		slot.preview  = args.Argv( 5 );
		slot.stamp	  = args.Argv( 7 );
		slot.location = args.Argv( 8 );
		slot.map	  = args.Argv( 9 );
		if ( atoi( args.Argv( 6 ) ) ) {
			if ( state.automatic.name.IsEmpty( ) ) {
				state.automatic = slot;
			}
		} else {
			state.slots.Append( slot );
		}
		return true;
	}
	if ( MenuEqual( op, "refresh" ) ) {
		ReadStorage( );
		return true;
	}
	if ( MenuEqual( op, "finished" ) ) {
		CloseControls( );
		return true;
	}
	if ( !state.editing ) {
		return false;
	}
	idStr	  &text	 = state.description;
	int		  &caret = state.caret;
	if ( MenuEqual( op, "home" ) || MenuEqual( op, "end" ) ) {
		caret = MenuEqual( op, "home" ) ? 0 : text.Length( );
		return true;
	}
	const bool erase = MenuEqual( op, "erase" );
	if ( erase || MenuEqual( op, "previous" ) ) {
		const int end = caret;
		if ( caret > 0 ) {
			do {
				--caret;
			} while ( caret > 0 && ( text[ caret ] & 0xc0 ) == 0x80 );
			if ( erase ) {
				text = text.Left( caret ) + text.Right( text.Length( ) - end );
			}
		}
		return true;
	}
	if ( MenuEqual( op, "next" ) ) {
		if ( caret < text.Length( ) ) {
			do {
				++caret;
			} while ( caret < text.Length( ) && ( text[ caret ] & 0xc0 ) == 0x80 );
		}
		return true;
	}
	if ( MenuEqual( op, "character" ) ) {
		const int ch = atoi( args.Argv( 2 ) );
		if ( ch >= 32 && ch != 127 && ch <= 0x10ffff ) {
			char	  encoded[ UTF8_MAX_BYTES + 1 ];
			const int n = LangDict_EncodeUtf8( ch, encoded );
			if ( n && text.Length( ) + n <= controls.page->GetInt( va( "%s1_maxchars", state.Prefix( ) ) ) ) {
				encoded[ n ] = 0;
				text.Insert( encoded, caret );
				caret += n;
			}
		}
		return true;
	}
	return false;
}

static void StorageAction( const char *action ) {
	const storagePage_t &state = controls.storage;
	if ( !PauseAvailable( state.page - 1 ) ) {
		return;
	}
	idCmdArgs request;
	request.AppendArg( "classicSlots" );
	request.AppendArg( action );
	if ( MenuEqual( action, "save" ) ) {
		request.AppendArg( state.description );
	} else {
		const bool resume = MenuEqual( action, "resume" );
		if ( !resume && !state.Selected( ) ) {
			return;
		}
		const storageSlot_t &slot = resume ? state.automatic : state.slots[ state.selection ];
		if ( slot.name.IsEmpty( ) ) {
			return;
		}
		request.AppendArg( slot.name );
		request.AppendArg( slot.stamp );
	}
	// SaveGame draws the player view synchronously for its thumbnail.
	controls.storage.capturing = MenuEqual( action, "save" );
	cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, request );
	controls.storage.capturing = false;
}

static void StorageList( const idVec4 &rect, bool drag ) {
	storagePage_t &state  = controls.storage;
	const int	   limit  = StorageLimit( state.slots.Num( ), controls.academy );
	const int	   y	  = controls.y - int( rect.y );
	const int	   height = int( rect.w );
	if ( drag ) {
		state.first = idMath::ClampInt( 0, limit, ( y - 25 ) * limit / ( height - 50 ) );
		return;
	}
	if ( controls.x > rect.x + rect.z - 16 ) {
		const int thumb = StorageThumb( controls.academy, height, state.slots.Num( ), state.first );
		if ( y >= thumb && y < thumb + 16 ) {
			controls.dragging = true;
		} else {
			const char *op = y < 16 ? "up" : y > height - 16 ? "down" : y < thumb ? "pageup" : "pagedown";
			StorageScroll( op, controls.academy, state.slots.Num( ), state.first );
		}
		return;
	}
	const int index = StoragePick( y, height, controls.academy, state.slots.Num( ), state.first );
	if ( controls.x == rect.x + rect.z - 16 || index < 0 ) {
		return;
	}
	const int  now	= Sys_Milliseconds( );
	const bool load = StorageDoubleClick( state.page == 1, state.lastRow, index, now - state.lastClick );
	state.lastClick = now;
	state.lastRow	= index;
	SelectStorage( index );
	if ( load ) {
		StorageAction( "load" );
	}
}

static void StorageConfirm( const char *op ) {
	storagePage_t &state = controls.storage;
	const bool	   click = MenuEqual( op, "click" );
	if ( click || MenuEqual( op, "move" ) ) {
		const int y = controls.academy ? 384 : 380;
		if ( MenuRect( controls.x, controls.y, controls.academy ? 78 : 245, y, 130, 24 ) ) {
			state.yes = false;
		} else if ( MenuRect( controls.x, controls.y, controls.academy ? 434 : 375, y, 130, 24 ) ) {
			state.yes = true;
		} else {
			return;
		}
	} else if ( MenuEqual( op, "tab" ) || MenuEqual( op, "previous" ) || MenuEqual( op, "next" ) ||
				MenuEqual( op, "up" ) || MenuEqual( op, "down" ) ) {
		state.yes = !state.yes;
	}
	if ( click || MenuEqual( op, "enter" ) ) {
		state.confirm = false;
		if ( state.yes ) {
			StorageAction( "delete" );
		}
	}
}

static bool StorageInput( const char *op ) {
	storagePage_t &state = controls.storage;
	const bool	   right = MenuEqual( op, "rightclick" );
	const bool	   wheel = MenuEqual( op, "wheelup" ) || MenuEqual( op, "wheeldown" );
	if ( right || wheel ) {
		const idVec4 rect = controls.page->GetVec4( va( "%s2_rect", state.Prefix( ) ) );
		if ( state.confirm || !MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
			return wheel;
		}
		StorageEditing( false );
		controls.row = StorageFirst + 2;
		if ( right ) {
			StorageList( rect, false );
			return true;
		}
	}
	if ( state.confirm ) {
		StorageConfirm( op );
		return true;
	}
	if ( controls.row == StorageFirst + 2 && !state.editing &&
		 StorageScroll( op, controls.academy, state.slots.Num( ), state.first ) ) {
		return true;
	}
	if ( MenuEqual( op, "enddrag" ) ) {
		controls.dragging = false;
		return true;
	}
	const bool move	 = MenuEqual( op, "move" );
	const bool click = MenuEqual( op, "click" );
	const int  step	 = MenuEqual( op, "previous" ) || MenuEqual( op, "up" ) ? -1 : 1;
	if ( move && controls.dragging ) {
		StorageList( controls.page->GetVec4( va( "%s2_rect", state.Prefix( ) ) ), true );
		return true;
	}
	if ( move || click ) {
		if ( click ) {
			StorageEditing( false );
		}
		controls.row = PauseHit( );
		if ( controls.row == state.page - 1 ) {
			controls.row = -1;
		}
		for ( int i = 1; i <= 8; ++i ) {
			if ( !state.Enabled( i, controls.academy ) ) {
				continue;
			}
			const idVec4 rect = controls.page->GetVec4( va( "%s%d_rect", state.Prefix( ), i ) );
			if ( MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
				controls.row = StorageFirst + i;
				if ( click && i == 2 ) {
					StorageList( rect, false );
					return true;
				}
				break;
			}
		}
		if ( move || controls.row < 0 ) {
			return true;
		}
	} else if ( MenuEqual( op, "tab" ) || MenuEqual( op, "down" ) || MenuEqual( op, "up" ) || MenuEqual( op, "next" ) ||
				MenuEqual( op, "previous" ) ) {
		StorageEditing( false );
		do {
			controls.row = StepControl( controls.row, step, StorageFirst + 9 );
		} while ( controls.row < StorageFirst ? controls.row == state.page - 1 || !PauseAvailable( controls.row )
											  : !state.Enabled( controls.row - StorageFirst, controls.academy ) );
		return true;
	} else if ( !MenuEqual( op, "enter" ) ) {
		return true;
	}
	if ( state.editing ) {
		StorageEditing( false );
		controls.row = StorageFirst + 4;
		return true;
	}
	if ( controls.row < 0 ) {
		return true;
	}
	if ( controls.row < StorageFirst ) {
		state.page = 0;
		return false;
	}
	switch ( controls.row - StorageFirst ) {
		case 1:
			StorageEditing( true );
			break;
		case 2:
			if ( state.Selected( ) ) {
				controls.row = StorageFirst + 4;
			}
			break;
		case 4:
			StorageAction( state.page == 1 ? "save" : "load" );
			break;
		case 5:
			state.confirm = true;
			state.yes	  = false;
			break;
		case 6:
			StorageAction( "resume" );
			break;
		case 8:
			controls.row = state.page - 1;
			state.page	 = 0;
			break;
	}
	return true;
}
