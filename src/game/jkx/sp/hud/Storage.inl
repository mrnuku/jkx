// Copyright (C) 2026 JKX
// Included by the Classic pause controller. Keep save handles opaque
// across the DLL boundary and let the session validate them again.
static void StorageEditing( bool active ) {
	controls.storage.editing = active;
	if ( active ) {
		// Menu_HandleKey starts at the first character. Only Outcast
		// forces overstrike on each entry into the field.
		controls.storage.caret = 0;
		if ( !controls.academy ) {
			controls.storage.overstrike = true;
		}
	}
	ui_classicControls.SetInteger( active ? -2 : -1 );
}

static void SelectStorage( int index ) {
	storagePage_t &state = controls.storage;
	state.selection		 = index;
	if ( !controls.academy ) {
		// UI_HandleLoadSelection fills ui_gameDesc only in Outcast.
		state.description = state.Selected( ) ? state.slots[ index ].label : "";
		const int limit	  = controls.page->GetInt( va( "%s1_maxchars", state.Prefix( ) ) );
		if ( limit > 0 && state.description.Length( ) > limit ) {
			state.description.CapLength( StorageBoundary( state.description, limit ) );
		}
		state.caret = 0;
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
	controls.dragging	 = false;
	state.capture		 = listCapture_t{ };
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
	const idMaterial *image =
		declManager->FindMaterial( va( "%s/controls/scrollbar_thumb", controls.academy ? "jk3" : "jk2" ), false );
	if ( !image || image->GetState( ) == DS_DEFAULTED || !image->ImageName( ) ) {
		common->Warning( "Missing Classic storage image scrollbar_thumb" );
		return;
	}
	controls.document->SetStateString( "scrollbar_thumb", image->ImageName( ) );
	controls.storage		   = storagePage_t{ };
	controls.storage.page	   = page;
	controls.storage.selection = -1;
	controls.dragging		   = false;
	controls.quit			   = 0;
	// Academy's setfocus savegamedesc highlights the field. Only a
	// mouse press or Enter starts Item_TextField_HandleKey.
	StorageEditing( false );
	controls.row = StorageFirst + ( controls.academy && page == 1 ? 1 : 2 );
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
	if ( MenuEqual( op, "enter" ) || MenuEqual( op, "close" ) || MenuEqual( op, "middleclick" ) ) {
		StorageEditing( false );
		return true;
	}
	if ( MenuEqual( op, "insert" ) ) {
		state.overstrike = !state.overstrike;
		return true;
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
			caret = StorageBoundary( text, caret - 1 );
			if ( erase ) {
				text = text.Left( caret ) + text.Right( text.Length( ) - end );
			}
		}
		return true;
	}
	if ( MenuEqual( op, "next" ) || MenuEqual( op, "delete" ) ) {
		const int end = StorageNext( text, caret );
		if ( MenuEqual( op, "next" ) ) {
			caret = end;
		} else if ( end > caret ) {
			text = text.Left( caret ) + text.Right( text.Length( ) - end );
		}
		return true;
	}
	if ( MenuEqual( op, "character" ) ) {
		const int ch = atoi( args.Argv( 2 ) );
		if ( ch >= 32 && ch != 127 && ch <= 0x10ffff ) {
			char	  encoded[ UTF8_MAX_BYTES + 1 ];
			const int n = LangDict_EncodeUtf8( ch, encoded );
			const int limit = controls.page->GetInt( va( "%s1_maxchars", state.Prefix( ) ) );
			const int end	= StorageReplaceEnd( text, text.Length( ), caret, state.overstrike, n, limit );
			if ( end >= 0 ) {
				encoded[ n ] = 0;
				text		 = text.Left( caret ) + encoded + text.Right( text.Length( ) - end );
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
	const bool overwrite = MenuEqual( action, "overwrite" );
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
		if ( overwrite ) {
			request.AppendArg( state.description.IsEmpty( ) ? slot.label : state.description );
		}
	}
	// SaveGame draws the player view synchronously for its thumbnail.
	controls.storage.capturing = overwrite || MenuEqual( action, "save" );
	cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, request );
	controls.storage.capturing = false;
}

static void StorageFrame( ) {
	storagePage_t &state = controls.storage;
	if ( !controls.dragging || !state.capture.step || !state.capture.Repeat( Sys_Milliseconds( ) ) ) {
		return;
	}
	const idVec4 rect = controls.page->GetVec4( va( "%s2_rect", state.Prefix( ) ) );
	if ( MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
		StorageScroll( state.capture.step < 0 ? "up" : "down", controls.academy, state.slots.Num( ), state.first );
	}
}

static void StorageList( const idVec4 &rect, bool drag ) {
	storagePage_t &state  = controls.storage;
	const int	   limit  = StorageLimit( state.slots.Num( ), controls.academy );
	const int	   y	  = controls.y - int( rect.y );
	const int	   height = int( rect.w );
	if ( drag ) {
		if ( !state.capture.step ) {
			state.capture.Drag( y, height, limit, state.first );
		}
		return;
	}
	if ( controls.x > rect.x + rect.z - 16 ) {
		const int thumb = StorageThumbPosition( controls.academy, height, state.slots.Num( ), state.first );
		const int step	= y < 16 ? -1 : y > height - 16 ? 1 : 0;
		if ( step || ( y > thumb && y < thumb + 16 ) ) {
			state.capture.Begin( step, y, Sys_Milliseconds( ) );
			controls.dragging = true;
			if ( step ) {
				StorageScroll( step < 0 ? "up" : "down", controls.academy, state.slots.Num( ), state.first );
			}
		} else if ( ( y > 16 && y < thumb ) || y > thumb + 16 ) {
			StorageScroll( y < thumb ? "pageup" : "pagedown", controls.academy, state.slots.Num( ), state.first );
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
	// Outcast only calls feederSelection when the save changes. Clicking
	// the same slot must not discard edits to its description.
	if ( StorageNotify( controls.academy, state.selection, index ) ) {
		SelectStorage( index );
	}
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
			StorageAction( controls.row == StorageFirst + 6 ? "overwrite" : "delete" );
		}
	}
}

static bool StorageInput( const char *op ) {
	storagePage_t &state = controls.storage;
	if ( controls.dragging && !MenuEqual( op, "move" ) ) {
		controls.dragging = false;
		state.capture	  = listCapture_t{ };
	}
	const bool	   right = MenuEqual( op, "rightclick" );
	const bool	   wheel = MenuEqual( op, "wheelup" ) || MenuEqual( op, "wheeldown" );
	if ( right && state.page == 1 && !state.confirm ) {
		const idVec4 rect = controls.page->GetVec4( "save1_rect" );
		if ( MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
			controls.row = StorageFirst + 1;
			StorageEditing( true );
			return true;
		}
	}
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
	// Wheel, up/down and paging retain the retail viewport-only behavior.
	// Left/right on the list select a save without requiring a mouse.
	if ( controls.row == StorageFirst + 2 && state.slots.Num( ) && !state.editing &&
		 ( MenuEqual( op, "previous" ) || MenuEqual( op, "next" ) ) ) {
		const int direction = MenuEqual( op, "previous" ) ? -1 : 1;
		const int index = state.Selected( ) ? idMath::ClampInt( 0, state.slots.Num( ) - 1, state.selection + direction )
											: state.first;
		if ( index != state.selection ) {
			SelectStorage( index );
			state.first = idMath::ClampInt( Max( 0, index - StorageRows( controls.academy ) + 1 ), index, state.first );
			state.lastRow = -1;
		}
		return true;
	}
	if ( controls.row == StorageFirst + 2 && !state.editing &&
		 StorageScroll( op, controls.academy, state.slots.Num( ), state.first ) ) {
		return true;
	}
	const bool move	 = MenuEqual( op, "move" );
	const bool click = MenuEqual( op, "click" );
	const int  step	 = MenuEqual( op, "previous" ) || MenuEqual( op, "up" ) ? -1 : 1;
	if ( move && state.editing ) {
		return true;
	}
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
			const idVec4 rect = controls.page->GetVec4( va( "%s%d_rect", i == 6 ? "load" : state.Prefix( ), i ) );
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
	if ( controls.row < 0 ) {
		return true;
	}
	if ( controls.row < StorageFirst ) {
		state.page = 0;
		return false;
	}
	const int row = controls.row - StorageFirst;
	if ( !state.Enabled( row, controls.academy ) ) {
		return true;
	}
	SetupCue( va( "%s%d_sound", row == 6 ? "load" : state.Prefix( ), row ) );
	switch ( controls.row - StorageFirst ) {
		case 1:
			StorageEditing( true );
			break;
		case 2:
			if ( !state.Selected( ) && state.slots.Num( ) ) {
				SelectStorage( state.first );
			}
			if ( state.Selected( ) ) {
				controls.row = StorageFirst + 4;
			}
			break;
		case 4:
			StorageAction( state.page == 1 ? "save" : "load" );
			break;
		case 6:
			if ( state.page == 2 ) {
				StorageAction( "resume" );
				break;
			}
			// A separate command keeps ordinary Save on Raven's fresh-slot path.
			[[fallthrough]];
		case 5:
			state.lastRow = -1;
			state.confirm = true;
			state.yes	  = false;
			if ( LogEnabled( d_world, 2 ) ) {
				common->Printf( "Classic storage: confirm %s\n", row == 6 ? "overwrite" : "delete" );
			}
			break;
		case 8:
			controls.row = state.page - 1;
			state.page	 = 0;
			break;
	}
	return true;
}
