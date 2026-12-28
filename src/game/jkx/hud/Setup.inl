// Copyright (C) 2026 JKX
#include "SetupOptions.inl"

static void SetupCue( const char *key ) {
	const char			*name  = controls.page->GetString( key );
	const idSoundShader *sound = *name ? declManager->FindSound( name, false ) : nullptr;
	if ( sound ) {
		soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, sound->GetName( ) );
	}
}

static void SetupActionCue( int row ) {
	SetupCue( row == 34 ? "setup_back_sound" : va( "setup%d_sound", row ) );
}

static void ApplySetupLanguage( ) {
	setupPage_t &s = controls.setup;
	if ( s.voice != s.originalVoice ) {
		cvarSystem->SetCVarString( "s_language", voiceLanguages[ s.voice ] );
		s.originalVoice = s.voice;
	}
	if ( s.language == s.originalLanguage ) {
		return;
	}
	// Reload the dictionary after input dispatch. The retained document
	// reads its string IDs again on paint without releasing key capture.
	cvarSystem->SetCVarString( "sys_lang", setupLanguages[ s.language ] );
	s.originalLanguage = s.language;
	cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "reloadLanguage\n" );
}

static int PauseHit( );
static void ActivatePause( int row );

static bool OpenSetup( ) {
	if ( controls.page->GetInt( "setup_count" ) < SetupRows ) {
		return false;
	}
	static const char *const art[] = { "menu_boxred", "eax", "greyscale" };
	for ( const char *name : art ) {
		const idMaterial *image =
			declManager->FindMaterial( va( "%s/controls/%s", controls.academy ? "jk3" : "jk2", name ), false );
		if ( !image || image->GetState( ) == DS_DEFAULTED || !image->ImageName( ) || !*image->ImageName( ) ) {
			return false;
		}
		controls.document->SetStateString( name, image->ImageName( ) );
	}
	controls.row	   = -1;
	controls.dragging  = false;
	setupPage_t &s	   = controls.setup;
	s				   = { };
	s.driverFocus	   = false;
	s.page			   = 1;
	s.censored		   = cvarSystem->GetCVarBool( "ui_iscensored" );
	s.language		   = 0;
	for ( int i = 0; i < SetupLanguageCount; ++i ) {
		if ( !idStr::Icmp( cvarSystem->GetCVarString( "sys_lang" ), setupLanguages[ i ] ) ) {
			s.language = i;
			break;
		}
	}
	s.originalLanguage = s.language;
	for ( int i = 0; i < VoiceLanguageCount; ++i ) {
		if ( !idStr::Icmp( cvarSystem->GetCVarString( "s_language" ), voiceLanguages[ i ] ) ) {
			s.voice = i;
			break;
		}
	}
	s.originalVoice = s.voice;

	s.focus			   = controls.page->GetInt( "setup_focus", "-1" );
	videoDraft_t &v	   = s.original;
	v.width			   = renderSystem->GetScreenWidth( );
	v.height		   = renderSystem->GetScreenHeight( );
	v.mode			   = SetupMode( v.width, v.height );
	v.fullscreen	   = cvarSystem->GetCVarBool( "r_fullscreen" );
	v.picmip		   = cvarSystem->GetCVarInteger( "image_picmip" );
	const char *filter = cvarSystem->GetCVarString( "image_filter" );
	v.filter		   = !idStr::Icmp( filter, "GL_LINEAR_MIPMAP_LINEAR" )	  ? 0
						 : !idStr::Icmp( filter, "GL_LINEAR_MIPMAP_NEAREST" ) ? 1
																			  : -1;
	v.preset		   = 4;
	s.video			   = v;
	return true;
}

static void OpenDriver( ) {
	setupPage_t &s = controls.setup;
	if ( !controls.page->FindKey( "driver_info_rect" ) || !controls.page->FindKey( "driver_done_text" ) ) {
		return;
	}
	controls.dragging = false;
	s.driver		  = true;
	s.driverFocus	  = false;
	s.focus			  = controls.page->GetInt( "setup41_focus", "-1" );
}

static void CloseDriver( bool escape ) {
	if ( escape ) {
		SetupCue( "driver_onesc" );
	}
	SetupCue( "driver_onclose" );
	controls.setup.driver	   = false;
	controls.setup.driverFocus = false;
	if ( escape ) {
		OpenSetup( );
	}
}

static void DriverInput( const char *op ) {
	const bool	 click = MenuEqual( op, "click" ) || MenuEqual( op, "rightclick" );
	const idVec4 rect  = controls.page->GetVec4( "driver_done_rect" );
	const bool	 hit   = MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w );
	setupPage_t &s	   = controls.setup;
	// WINDOW_POPUP keeps out-of-bounds clicks from reaching Video 2.
	if ( click || MenuEqual( op, "move" ) ) {
		controls.pointer = true;
		s.driverFocus	 = hit;
	} else if ( MenuEqual( op, "up" ) || MenuEqual( op, "down" ) ) {
		controls.pointer = false;
		s.driverFocus	 = true;
	}
	if ( s.DriverDone( click, hit, MenuEqual( op, "enter" ) ) ) {
		CloseDriver( false );
	}
}

static void BackSetup( ) {
	setupPage_t &s	  = controls.setup;
	controls.dragging = false;
	s				  = { };
	controls.modNames.Clear( );
	controls.modFolders.Clear( );
	controls.row = controls.multiplayer ? 5 : 3;
}

static bool SetupCondition( const idStr &slot, bool visibility ) {
	const idDict &page = *controls.page;
	const char	 *test = page.GetString( slot + "_cvartest" );
	if ( !*test ) {
		return true;
	}
	const int value = MenuEqual( test, "r_ext_texture_filter_anisotropic_avail" )
						  ? int( renderSystem->GetGLConfig( ).anisotropicAvailable )
						  : cvarSystem->GetCVarInteger( test );
	return SetupPredicate( value, page.GetInt( slot + ( visibility ? "_showcvar" : "_enablecvar" ) ),
						   page.GetInt( slot + ( visibility ? "_hidecvar" : "_disablecvar" ) ) );
}

bool SetupEaxVisible( ) {
	return SetupCondition( "setup_eax", true );
}

bool SetupVisible( int row ) {
	return row < controls.page->GetInt( "setup_count" ) &&
		   controls.setup.Visible( row, controls.academy, controls.multiplayer ) &&
		   SetupCondition( va( "setup%d", row ), true );
}

bool SetupEnabled( int row ) {
	const setupPage_t &s = controls.setup;
	if ( !SetupVisible( row ) || !SetupCondition( va( "setup%d", row ), false ) ) {
		return false;
	}
	if ( s.page == 6 ) {
		return row == 32 || row == 33;
	}
	if ( row >= 6 && row <= 10 ) {
		float gain = 0;
		return ReadSetupSound( row, gain );
	}
	if ( row >= SetupModsTab ) {
		return row != SetupModsLoad || s.modCount > 0;
	}
	if ( row == 41 || row == 62 || row == 51 || row == 52 || row == 54 ) {
		return true;
	}
	if ( row >= 35 ) {
		float value = 0;
		return ReadSetupOption( row, value );
	}
	return row <= 4 || row == 15 || row == 16 || row == 17 || row == 19 || row == 21 || row == 23 || row == 25 ||
		   row == 27 || row == 28 || row == 34;
}

int SetupChoice( int row ) {
	const videoDraft_t &v	  = controls.setup.video;
	int					value = -1;
	switch ( row ) {
		case 52:
			return controls.setup.voice;
		case 10: {
			float on = 0;
			if ( !ReadSetupSound( row, on ) ) {
				return -1;
			}
			value = int( on );
			break;
		}
		case 17:
			value = v.preset;
			break;
		case 19:
			value = v.mode;
			break;
		case 21:
			value = v.fullscreen;
			break;
		case 23:
			value = v.picmip;
			break;
		case 25:
			value = v.filter;
			break;
		case 27:
			value = cvarSystem->GetCVarInteger( "r_swapInterval" );
			break;
		default: {
			float option = 0;
			if ( !ReadSetupOption( row, option ) ) {
				return -1;
			}
			value = int( option );
			break;
		}
	}
	const int count = controls.page->GetInt( va( "setup%d_count", row ) );
	for ( int i = 0; i < count; ++i ) {
		const char *key	   = va( "setup%d_choice%d_value", row, i );
		const int	option = row == 25
								 ? int( !idStr::Icmp( controls.page->GetString( key ), "GL_LINEAR_MIPMAP_NEAREST" ) )
								 : controls.page->GetInt( key );
		if ( option == value ) {
			return i;
		}
	}
	return -1;
}

static void ApplySetupVideo( ) {
	const videoDraft_t &v	   = controls.setup.video;
	const videoDraft_t &before = controls.setup.original;
	const bool			restart = v.Apply( before, cvarSystem );
	CloseControls( );
	if ( restart ) {
		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "vid_restart\n" );
	}
}

static void ResetSetup( ) {
	// Raven resets bindings before executing its title defaults. Scope
	// the restart to exposed options so the renderer and profile survive.
	CloseControls( );
	cmdSystem->BufferCommandText(
		CMD_EXEC_APPEND,
		"resetKeyboardMouse\nresetController\nexec controls.cfg\nexec force_controls.cfg\n"
		"reset r_mode\nreset r_customWidth\nreset r_customHeight\nreset r_fullscreen\nreset r_swapInterval\n"
		"reset image_picmip\nreset image_filter\nreset s_effectsVolume\nreset s_musicVolume\nreset s_dialogueVolume\n"
		"reset s_useEAXReverb\nreset in_alwaysRun\nreset cg_autoswitch\nreset in_freeLook\nreset m_pitch\n"
		"reset m_smooth\nreset m_strafeSmooth\nreset in_joystick\nreset "
		"in_joystickDeadZone\nreset r_gamma\nreset image_anisotropy\nreset g_decals\nreset g_classicDynamicLights\n"
		"reset ui_disableWeaponSway\nreset cg_saberAutoThird\nreset cg_gunAutoFirst\nreset cg_drawCrosshair\n"
		"reset cg_crosshairIdentifyTarget\nreset cg_drawCrosshairNames\nreset cg_footsteps\nreset "
		"g_subtitles\ns_restart\nvid_restart\n" );
}

static void ChangeSetup( int row, int step, bool mouse, bool press = false ) {
	setupPage_t &s = controls.setup;
	if ( row == 52 ) {
		SetupActionCue( row );
		s.voice = StepControl( s.voice, step, VoiceLanguageCount );
		if ( !controls.multiplayer ) {
			ApplySetupLanguage( );
		}
		return;
	}
	if ( row == 51 || row == 62 ) {
		SetupActionCue( row );
		// The restricted Outcast list contains English and Taiwanese (retail index 5).
		s.language = row == 62 ? ( s.language == 0 ? SetupLanguageCount - 1 : 0 )
							   : StepControl( s.language, step, SetupLanguageCount );
		if ( !controls.multiplayer ) {
			ApplySetupLanguage( );
		}
		return;
	}
	if ( ( row >= 6 && row <= 8 ) || row == 36 || ( row == 40 && controls.academy ) ) {
		float gain = 0;
		if ( row >= 35 ? ReadSetupOption( row, gain ) : ReadSetupSound( row, gain ) ) {
			float fraction = gain;
			if ( mouse ) {
				if ( !ControlSlider( va( "setup%d", row ), fraction, press ) ) {
					return;
				}
			} else {
				fraction += float( step ) / ( row == 40 ? 15 : ControlTrack( controls.multiplayer ) );
			}
			if ( press || !mouse ) {
				SetupActionCue( row );
			}
			if ( row >= 35 ) {
				SetSetupOption( row, fraction );
			} else {
				SetSetupSound( row, fraction );
			}
		}
		return;
	}
	const int choice = StepMulti( SetupChoice( row ), step, controls.page->GetInt( va( "setup%d_count", row ) ) );
	if ( choice < 0 ) {
		return;
	}
	SetupActionCue( row );
	const idStr key	  = va( "setup%d_choice%d_value", row, choice );
	const int	value = controls.page->GetInt( key );
	const bool	edited = s.modified || controls.page->GetBool( va( "setup%d_modified", row ) );
	switch ( row ) {
		case 10:
			SetSetupSound( row, float( value ) );
			return;
		case 17:
			s.video.Preset( value );
			s.modified = edited && s.video.Changed( s.original );
			return;
		case 19:
			s.video.mode = value;
			break;
		case 21:
			s.video.fullscreen = value;
			break;
		case 23:
			s.video.picmip = value;
			break;
		case 25:
			s.video.filter = !idStr::Icmp( controls.page->GetString( key ), "GL_LINEAR_MIPMAP_NEAREST" );
			break;
		case 27:
			cvarSystem->SetCVarInteger( "r_swapInterval", value );
			return;
		default:
			if ( row >= 35 ) {
				SetSetupOption( row, float( value ) );
				s.focus = controls.page->GetInt( va( "setup%d_focus", row ), va( "%d", row ) );
			}
			return;
	}
	s.video.preset = 4;
	s.modified	   = edited && s.video.Changed( s.original );
}

static void LoadSetupMods( ) {
	setupPage_t &s = controls.setup;
	controls.modNames.Clear( );
	controls.modFolders.Clear( );
	idModList *mods = fileSystem->ListMods( );
	for ( int i = 0; i < mods->GetNumMods( ); ++i ) {
		const char *label = mods->GetDisplayName( i );
		controls.modNames.Append( *label ? label : mods->GetMod( i ) );
		controls.modFolders.Append( mods->GetMod( i ) );
	}
	fileSystem->FreeModList( mods );
	s.modCount	  = controls.modNames.Num( );
	s.modFirst	  = 0;
	s.modSelected = s.modCount ? 0 : -1;
	s.page		  = SetupModsPage;
	s.focus		  = SetupModsTab;
}

static void RunSetupMod( ) {
	const int index = controls.setup.modSelected;
	if ( index < 0 || index >= controls.modFolders.Num( ) ) {
		return;
	}
	// Never dispatch a directory supplied by the UI or a stale feeder index.
	const idStr folder = controls.modFolders[ index ];
	idModList  *mods   = fileSystem->ListMods( );
	bool		found  = false;
	for ( int i = 0; i < mods->GetNumMods( ); ++i ) {
		if ( !folder.Cmp( mods->GetMod( i ) ) ) {
			found = true;
			break;
		}
	}
	fileSystem->FreeModList( mods );
	if ( !found ) {
		LoadSetupMods( );
		return;
	}
	BackSetup( );
	cvarSystem->SetCVarString( "fs_game", folder.c_str( ) );
	if ( !idStr::Icmp( cvarSystem->GetCVarString( "fs_game_base" ), "q4xbase" ) ) {
		cvarSystem->SetCVarString( "fs_game_base", "" );
	}
	cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "reloadEngine menu\n" );
}

static void ContinueSetup( setupTail_t tail ) {
	setupPage_t &s = controls.setup;
	if ( tail.afterCue ) {
		SetupActionCue( tail.row );
	}
	if ( tail.route == setupRoute_t::TAB ) {
		if ( tail.row == SetupModsTab ) {
			LoadSetupMods( );
			return;
		}
		s.page	= tail.row + 1;
		s.focus = controls.page->GetInt( va( "setup%d_focus", tail.row ), va( "%d", tail.row == 4 ? 16 : tail.row ) );
	} else if ( tail.route != setupRoute_t::NONE ) {
		BackSetup( );
		if ( tail.route == setupRoute_t::PAUSE ) {
			ActivatePause( tail.row );
		}
	}
}

static void RequestSetup( setupRoute_t route, int row, const idStr &slot ) {
	const bool button = route == setupRoute_t::TAB || row == 34;
	const bool after  = button && controls.page->GetBool( slot + "_playAfterDefer" );
	if ( button && !after ) {
		SetupActionCue( row );
	}
	controls.dragging = false;
	controls.row	  = -1;
	if ( !controls.setup.Defer( route, row, controls.page->FindKey( slot + "_defer" ) != nullptr, after ) ) {
		ContinueSetup( { route, row, after } );
	}
}

static void AnswerWarning( bool escape ) {
	setupPage_t &s	   = controls.setup;
	const bool	 apply = !escape && s.focus == 32;
	SetupCue( escape ? "vidwarn_onesc" : apply ? "vidwarn_yes_sound" : "vidwarn_no_sound" );
	SetupCue( "vidwarn_onclose" );
	if ( apply ) {
		s.deferred = { };
		ApplySetupVideo( );
		return;
	}
	// The arena menus resume the deferred script. Academy's in-game
	// discard explicitly refreshes Video 1 instead, even on a tab click.
	const setupTail_t tail =
		s.TakeDeferred( controls.page->GetBool( escape ? "vidwarn_onesc_runDeferred" : "vidwarn_no_runDeferred" ) );
	if ( tail.route == setupRoute_t::NONE ) {
		OpenSetup( );
	} else {
		ContinueSetup( tail );
	}
}

static void SetupEscape( ) {
	if ( controls.setup.page == 7 ) {
		AnswerWarning( true );
		return;
	}
	SetupCue( "setup_onesc" );
	RequestSetup( setupRoute_t::BACK, -1, "setup_onesc" );
}

static void WarningInput( const char *op ) {
	setupPage_t &s	   = controls.setup;
	const bool	 click = MenuEqual( op, "click" ) || MenuEqual( op, "rightclick" );
	if ( click || MenuEqual( op, "move" ) ) {
		controls.pointer = true;
		s.focus			 = -1;
		for ( int i = 32; i <= 33; ++i ) {
			const idVec4 rect = controls.page->GetVec4( i == 32 ? "vidwarn_yes_rect" : "vidwarn_no_rect" );
			if ( MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
				s.focus = i;
				break;
			}
		}
	} else if ( MenuEqual( op, "up" ) || MenuEqual( op, "down" ) ) {
		controls.pointer  = false;
		const int order[] = { controls.page->FindKeyIndex( "vidwarn_yes_rect" ),
							  controls.page->FindKeyIndex( "vidwarn_no_rect" ) };
		s.focus			  = 32 + SetupFocusStep( order, 2, s.focus - 32, MenuEqual( op, "up" ) ? -1 : 1 );
	}
	if ( s.focus >= 32 && ( click || MenuEqual( op, "enter" ) ) ) {
		AnswerWarning( false );
	}
}

static void ModListPointer( bool drag ) {
	setupPage_t &s	  = controls.setup;
	const idVec4 rect = controls.page->GetVec4( "setup64_rect" );
	const float	 y	  = controls.y - rect.y - 1;
	if ( drag ) {
		s.ScrollMods( idMath::Ftoi( ( y - 24 ) * s.LastModStart( ) / ( rect.w - 50 ) + 0.5f ) );
	} else if ( controls.x < rect.x + rect.z - 17 ) {
		if ( y >= 0 ) {
			s.SelectMod( idMath::Ftoi( y / 16 ) );
		}
	} else if ( y < 16 || y >= rect.w - 18 ) {
		s.ScrollMods( s.modFirst + ( y < 16 ? -1 : 1 ) );
	} else {
		const float thumb = 16 + ( rect.w - 50 ) * s.modFirst / ( s.LastModStart( ) ? s.LastModStart( ) : 1 );
		if ( y < thumb || y >= thumb + 16 ) {
			s.ScrollMods( s.modFirst + ( y < thumb ? -SetupModLines : SetupModLines ) );
		} else {
			controls.dragging = true;
		}
	}
}

static bool SetupInput( const char *op ) {
	if ( controls.setup.page == 7 ) {
		WarningInput( op );
		return true;
	}
	if ( controls.setup.driver ) {
		DriverInput( op );
		return true;
	}
	if ( OutsideControls( op, true ) ) {
		SetupCue( "setup_onclose" );
		BackSetup( );
		// Only the primary button can activate the underlying pause bar.
		return !MenuEqual( op, "click" );
	}
	setupPage_t &s		   = controls.setup;
	const bool	 move	   = MenuEqual( op, "move" );
	const bool	 click = MenuEqual( op, "click" );
	const bool	 right	   = MenuEqual( op, "rightclick" );
	const bool	 middle	   = MenuEqual( op, "middleclick" );
	const bool	 wheelUp   = MenuEqual( op, "wheelup" );
	const bool	 wheelDown = MenuEqual( op, "wheeldown" );
	if ( MenuEqual( op, "enddrag" ) ) {
		controls.dragging = false;
		return true;
	}
	if ( move && controls.dragging ) {
		if ( s.focus == SetupModsList ) {
			ModListPointer( true );
			return true;
		}
		ChangeSetup( s.focus, 0, true );
		return true;
	}
	controls.dragging = false;
	if ( move || click || right || middle ) {
		const int oldFocus = s.focus;
		const int oldBar   = controls.row;
		controls.pointer = true;
		controls.row	 = -1;
		s.focus			 = -1;
		for ( int i = 0; i < SetupFocusRows; ++i ) {
			if ( !SetupEnabled( i ) ) {
				continue;
			}
			const idVec4 rect = controls.page->GetVec4( i == 34 ? "setup_back_rect" : va( "setup%d_rect", i ) );
			if ( MenuRect( controls.x, controls.y, rect.x, rect.y, rect.z, rect.w ) ) {
				s.focus = i;
				break;
			}
		}
		if ( s.focus < 0 && s.page != 6 ) {
			controls.row = PauseHit( );
			if ( click && controls.row >= 0 ) {
				const int target = controls.row;
				if ( target != ( controls.multiplayer ? 5 : 3 ) ) {
					RequestSetup( setupRoute_t::PAUSE, target, va( "setup_pause%d", target ) );
				}
				return true;
			}
		}
		if ( move ) {
			ControlFocusCue( oldFocus, s.focus );
			ControlFocusCue( oldBar, controls.row );
			return true;
		}
	}
	if ( right || middle || ( ( wheelUp || wheelDown ) && controls.pointer ) ) {
		const char *type = s.focus < 0 ? "" : controls.page->GetString( va( "setup%d_type", s.focus ) );
		if ( MenuEqual( type, "multi" ) ) {
			const int step = MultiPointerStep( controls.academy, right, wheelUp, wheelDown );
			if ( step ) {
				ChangeSetup( s.focus, step, false );
				return true;
			}
		}
		if ( right || middle ) {
			if ( MenuEqual( type, "slider" ) ) {
				ChangeSetup( s.focus, 1, true, true );
			} else if ( right ) {
				SetupEscape( );
			}
			return true;
		}
	}
	const bool up = MenuEqual( op, "up" ) || wheelUp;
	if ( s.focus == SetupModsList &&
		 ( up || wheelDown || MenuEqual( op, "down" ) || MenuEqual( op, "pageup" ) || MenuEqual( op, "pagedown" ) ) ) {
		const int step = MenuEqual( op, "pageup" )	   ? -SetupModLines
						 : MenuEqual( op, "pagedown" ) ? SetupModLines
						 : up						   ? -1
													   : 1;
		s.ScrollMods( s.modFirst + step );
		return true;
	}
	if ( up || MenuEqual( op, "tab" ) || MenuEqual( op, "down" ) || MenuEqual( op, "wheeldown" ) ) {
		controls.row	 = -1;
		controls.pointer = false;
		int order[ SetupFocusRows ];
		for ( int i = 0; i < SetupFocusRows; ++i ) {
			order[ i ] = SetupEnabled( i )
							 ? controls.page->FindKeyIndex( i == 34 ? "setup_back_group" : va( "setup%d_group", i ) )
							 : -1;
		}
		const int next = SetupFocusStep( order, SetupFocusRows, s.focus, up ? -1 : 1 );
		ControlFocusCue( s.focus, next );
		s.focus = next;
		return true;
	}
	const int row = s.focus;
	if ( !SetupEnabled( row ) ) {
		return true;
	}
	const bool previous = MenuEqual( op, "previous" );
	if ( previous || MenuEqual( op, "next" ) ) {
		if ( row >= SetupModsTab ) {
			return true;
		}
		ChangeSetup( row, previous ? -1 : 1, false );
		return true;
	}
	if ( !click && !MenuEqual( op, "enter" ) ) {
		return true;
	}
	if ( row == SetupModsList ) {
		if ( click ) {
			ModListPointer( false );
		}
		return true;
	}
	if ( row == SetupModsLoad ) {
		SetupActionCue( row );
		RunSetupMod( );
		return true;
	}
	if ( row < 5 || row == 34 || row == SetupModsTab ) {
		RequestSetup( row == 34 ? setupRoute_t::BACK : setupRoute_t::TAB, row,
					  row == 34 ? "setup_back" : va( "setup%d", row ) );
		return true;
	}
	if ( !MenuEqual( controls.page->GetString( va( "setup%d_type", row ) ), "multi" ) &&
		 !MenuEqual( controls.page->GetString( va( "setup%d_type", row ) ), "slider" ) ) {
		SetupActionCue( row );
	}
	if ( row == 41 ) {
		OpenDriver( );
	} else if ( row == 54 ) {
		ApplySetupLanguage( );
		s.focus = SetupVisible( 51 ) ? 51 : 62;
	} else if ( row == 15 ) {
		ResetSetup( );
	} else if ( row == 16 && controls.multiplayer ) {
		OpenSetup( );
	} else if ( row == 16 ) {
		BackSetup( );
	} else if ( row == 28 || row == 33 ) {
		s.page	= row == 28 ? 6 : 1;
		s.focus = controls.page->GetInt( va( "setup%d_focus", row ), "-1" );
	} else if ( row == 32 ) {
		ApplySetupVideo( );
	} else {
		ChangeSetup( row, 1, click || controls.pointer, click );
	}
	return true;
}
