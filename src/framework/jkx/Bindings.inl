// Copyright (C) 2026 JKX
// controls.menu orders the same commands differently in the two campaigns.
// Keep the visual index out of the key table. Only bind known native actions.
static const int campaignControlRows = 6 * 15 + 12;

static idStr Session_ControlRowKey( bool arena, int index ) {
	static const char *const groups[] = { "row", "attack", "weapon", "force", "inventory", "quick", "other" };
	// Both MP menus replace Quick with the second alignment page.
	return va( "%s%d", arena && index / 15 == 5 ? "forceAlt" : groups[ index / 15 ], index % 15 );
}

static int Session_CampaignControlSlot( const idDeclEntityDef *page, int index, bool arena ) {
	if ( !page || index < 0 || index >= campaignControlRows ) {
		return -1;
	}
	const char *command = page->dict.GetString( Session_ControlRowKey( arena, index ) + "_command" );
	for ( int i = 0; i < jkx::ControlSlots; ++i ) {
		if ( !idStr::Icmp( command, jkx::ControlRetail( i ) ) && jkx::ControlCommand( i ) ) {
			return i;
		}
	}
	return -1;
}

static const idDeclEntityDef *Session_CampaignControls( int title, bool arena ) {
	if ( title != 2 && title != 3 ) {
		return NULL;
	}
	return static_cast<const idDeclEntityDef *>(
		declManager->FindType( DECL_ENTITYDEF, va( "jk%d/hud/controls_%s", title, arena ? "mp" : "sp" ), false ) );
}

static const char *Session_ControlsBinding( int row ) {
	if ( row < 0 ) {
		return NULL;
	}
	return row < RETAINED_CONTROLS_ROWS ? RETAINED_CONTROLS_BINDINGS[ row ]
										: jkx::ControlCommand( row - RETAINED_CONTROLS_ROWS );
}

void idSessionLocal::PublishClassicBindings( idUserInterface *gui ) {
	const int			   title = gui->State( ).GetInt( "jk.bindTitle" );
	const bool			   arena = gui->State( ).GetBool( "jk.arena" );
	const idDeclEntityDef *page	 = Session_CampaignControls( title, arena );
	// Both campaign controls.menu pages paint UI_KEYBINDSTATUS separately.
	// Keep the assigned keys visible until capture actually changes them.
	const bool pending = page && !arena && retainedControlsCapture >= RETAINED_CONTROLS_ROWS;
	gui->SetStateBool( "jk.bindPending", pending );
	gui->SetStateString( "jk.bindStatus",
						 pending ? common->GetLanguageDict( )->GetString( page->dict.GetString( "status_text" ) )
								 : "" );
	if ( page ) {
		gui->SetStateInt( "jk.changeInput", 0 );
		game->HandleMainMenuCommands( "jkControlOptions", gui );
		if ( title == 2 ) {
			game->HandleMainMenuCommands( "jkCampaign", gui );
		}
		for ( int index = 0; index < campaignControlRows; ++index ) {
			const int slot = Session_CampaignControlSlot( page, index, arena );
			if ( arena ) {
				const idStr row	  = Session_ControlRowKey( true, index );
				const char *label = page->dict.GetString( row + "_text" );
				const char *hint  = page->dict.GetString( row + "_desc" );
				gui->SetStateString( va( "jk.label%d", index ),
									 *label ? common->GetLanguageDict( )->GetString( label ) : "" );
				gui->SetStateString( va( "jk.hint%d", index ),
									 *hint ? common->GetLanguageDict( )->GetString( hint ) : "" );
			}
			const char *command = jkx::ControlCommand( slot );
			const idStr field	= va( "jk.keys%d", index );
			const char *keys	= !command ? ""
								  : arena && retainedControlsCapture == RETAINED_CONTROLS_ROWS + slot
									  ? common->GetLanguageDict( )->GetString( "#str_07000" )
									  : idKeyInput::KeysFromBindingForMenu( command );
			gui->SetStateString( field.c_str( ), keys );
		}
	}
}

static bool Session_ClassicBindingRow( idUserInterface *gui, const std::string &focus, int &row ) {
	const int title = gui->State( ).GetInt( "jk.bindTitle" );
	if ( title ) {
		static const char key[] = "jk-bind-";
		if ( focus.compare( 0, sizeof( key ) - 1, key ) != 0 ) {
			row = -1;
			return true;
		}
		const int  index = atoi( focus.c_str( ) + sizeof( key ) - 1 );
		const bool arena = gui->State( ).GetBool( "jk.arena" );
		if ( focus != va( "%s%d-%d%s", key, index, title, arena ? "mp" : "" ) ) {
			row = -1;
			return true;
		}
		const int slot = Session_CampaignControlSlot( Session_CampaignControls( title, arena ), index, arena );
		row			   = slot < 0 ? -1 : RETAINED_CONTROLS_ROWS + slot;
		return true;
	}
	return false;
}

bool idSessionLocal::HandleClassicControls( idUserInterface *gui, const char *request ) {
	const int			   title = gui->State( ).GetInt( "jk.bindTitle" );
	const bool			   arena = gui->State( ).GetBool( "jk.arena" );
	const idDeclEntityDef *page	 = Session_CampaignControls( title, arena );
	if ( page && retainedControlsCapture < 0 ) {
		const char *const sliders[] = { "jkSensitivity", "jkDeadZone" };
		int				  slider	= 0;
		int				  value		= 0;
		const bool		  drag		= Session_RetainedValueRequest( request, sliders, 2, slider, value );
		if ( drag || !idStr::Icmp( request, "jkControlItem" ) ) {
			const int tab	 = gui->State( ).GetInt( "jk.bindGroup" );
			const int change = drag ? ( slider				   ? ( arena ? 6 : 7 )
										: title == 3 && !arena ? 3
															   : 2 )
									: gui->State( ).GetInt( "jk.inputStep" );
			if ( change < -11 || change > 11 ) {
				return true;
			}
			const int option = idMath::Abs( change ) - 1;
			if ( change ) {
				if ( tab != ( option < 9 ? 7 : 6 ) || !gui->State( ).GetBool( va( "jk.available%d", option ) ) ) {
					return true;
				}
				gui->SetStateInt( "jk.changeInput", change );
				gui->SetStateInt( "jk.inputValue", drag ? value : -1 );
				game->HandleMainMenuCommands( "jkControlOptions", gui );
				gui->SetStateInt( "jk.changeInput", 0 );
				gui->StateChanged( common->GetPresentationTime( ) );
			}
			if ( menuSoundWorld && !drag ) {
				menuSoundWorld->PlayShaderDirectly( !change && title == 3 ? "jk3/hud_select"
													: title == 2		  ? "sound/jk2/interface/button1"
																		  : "sound/jk3/interface/button1" );
			}
			return true;
		}
	}
	if ( page && menuSoundWorld && !idStr::Icmp( request, "controlsBack" ) ) {
		menuSoundWorld->PlayShaderDirectly( page->dict.GetString( "controls_onesc" ) );
	}
	return false;
}

void idSessionLocal::PlayBindingSelection( ) {
	const int title = guiRetainedControls->State( ).GetInt( "jk.bindTitle" );
	if ( title && menuSoundWorld ) {
		menuSoundWorld->PlayShaderDirectly( title == 2 ? "sound/jk2/interface/button1"
													   : "sound/jk3/interface/button1" );
	} else {
		HandleMainMenuCommands( "play main_menu_selection" );
	}
}
