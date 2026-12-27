static int PauseHit( );

static bool OpenSetup( ) {
	if ( controls.page->GetInt( "setup_count" ) != 34 ) {
		return false;
	}
	static const char *const art[] = { "menu_boxred", "eax" };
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
	s.page			   = 1;
	s.focus			   = controls.academy && !controls.multiplayer ? 17 : -1;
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

static void BackSetup( ) {
	setupPage_t &s	  = controls.setup;
	controls.dragging = false;
	if ( s.page != 6 && s.video.Changed( s.original ) ) {
		s.page	= 6;
		s.focus = 33;
		return;
	}
	s			 = { };
	controls.row = controls.multiplayer ? 5 : 3;
}

bool SetupEnabled( int row ) {
	const setupPage_t &s = controls.setup;
	if ( !s.Visible( row, controls.academy, controls.multiplayer ) ) {
		return false;
	}
	if ( s.page == 6 ) {
		return row == 32 || row == 33;
	}
	if ( row >= 6 && row <= 10 ) {
		float gain = 0;
		return ReadSetupSound( row, gain );
	}
	return row == 0 || row == 2 || row == 4 || row == 15 || row == 16 || row == 17 || row == 19 || row == 21 ||
		   row == 23 || row == 25 || row == 27 || row == 28 || row == 34;
}

int SetupChoice( int row ) {
	const videoDraft_t &v	  = controls.setup.video;
	int					value = -1;
	switch ( row ) {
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
		default:
			return -1;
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
	if ( v.mode != before.mode ) {
		for ( const videoSize_t &size : setupModes ) {
			if ( size.mode == v.mode ) {
				cvarSystem->SetCVarInteger( "r_mode", -1 );
				cvarSystem->SetCVarInteger( "r_customWidth", size.width );
				cvarSystem->SetCVarInteger( "r_customHeight", size.height );
				break;
			}
		}
	}
	if ( v.fullscreen != before.fullscreen ) {
		cvarSystem->SetCVarBool( "r_fullscreen", v.fullscreen != 0 );
	}
	if ( v.picmip != before.picmip ) {
		cvarSystem->SetCVarInteger( "image_picmip", v.picmip );
	}
	if ( v.filter != before.filter ) {
		cvarSystem->SetCVarString( "image_filter", v.filter ? "GL_LINEAR_MIPMAP_NEAREST" : "GL_LINEAR_MIPMAP_LINEAR" );
	}
	CloseControls( );
	cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "vid_restart\n" );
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
		"in_joystickDeadZone\ns_restart\nvid_restart\n" );
}

static void ChangeSetup( int row, int step, bool mouse ) {
	setupPage_t &s = controls.setup;
	if ( row >= 6 && row <= 8 ) {
		float gain = 0;
		if ( ReadSetupSound( row, gain ) ) {
			const int x		= SoundTrackLeft( controls.academy, controls.multiplayer );
			const int width = SoundTrackWidth( controls.multiplayer );
			if ( mouse && !controls.dragging ) {
				if ( controls.x < x - 6 || controls.x > x + width + 6 ) {
					return;
				}
				controls.dragging = idMath::Fabs( controls.x - x - width * gain ) <= 6;
			}
			SetSetupSound( row, mouse ? ControlFraction( controls.x, x, x + width ) : gain + float( step ) / width );
		}
		return;
	}
	const int choice = StepControl( SetupChoice( row ), step, controls.page->GetInt( va( "setup%d_count", row ) ) );
	if ( choice < 0 ) {
		return;
	}
	const idStr key	  = va( "setup%d_choice%d_value", row, choice );
	const int	value = controls.page->GetInt( key );
	switch ( row ) {
		case 10:
			SetSetupSound( row, float( value ) );
			return;
		case 17:
			s.video.Preset( value );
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
			return;
	}
	s.video.preset = 4;
}

static bool SetupInput( const char *op ) {
	setupPage_t &s	   = controls.setup;
	const bool	 move  = MenuEqual( op, "move" );
	const bool	 click = MenuEqual( op, "click" );
	if ( MenuEqual( op, "rightclick" ) ) {
		BackSetup( );
		return true;
	}
	if ( MenuEqual( op, "enddrag" ) ) {
		controls.dragging = false;
		return true;
	}
	if ( move && controls.dragging ) {
		ChangeSetup( s.focus, 0, true );
		return true;
	}
	if ( move || click ) {
		controls.pointer = true;
		controls.row	 = -1;
		s.focus			 = -1;
		for ( int i = 0; i <= 34; ++i ) {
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
				BackSetup( );
				return s.page != 0;
			}
		}
		if ( move ) {
			return true;
		}
	}
	const bool up = MenuEqual( op, "up" ) || MenuEqual( op, "wheelup" );
	if ( up || MenuEqual( op, "down" ) || MenuEqual( op, "wheeldown" ) ) {
		controls.row	 = -1;
		controls.pointer = false;
		for ( int i = 0; i < 35; ++i ) {
			s.focus = StepControl( s.focus, up ? -1 : 1, 35 );
			if ( SetupEnabled( s.focus ) ) {
				break;
			}
		}
		return true;
	}
	const int row = s.focus;
	if ( !SetupEnabled( row ) ) {
		return true;
	}
	const bool previous = MenuEqual( op, "previous" );
	if ( previous || MenuEqual( op, "next" ) ) {
		ChangeSetup( row, previous ? -1 : 1, false );
		return true;
	}
	if ( !click && !MenuEqual( op, "enter" ) ) {
		return true;
	}
	if ( row < 5 ) {
		if ( s.page != row + 1 && s.video.Changed( s.original ) ) {
			BackSetup( );
			return true;
		}
		s.page	= row + 1;
		s.focus = s.page == 5 ? 16 : row;
	} else if ( row == 15 ) {
		ResetSetup( );
	} else if ( row == 16 && controls.multiplayer ) {
		OpenSetup( );
	} else if ( row == 16 || row == 34 || row == 33 ) {
		BackSetup( );
	} else if ( row == 28 || row == 32 ) {
		ApplySetupVideo( );
	} else {
		ChangeSetup( row, 1, click );
	}
	return true;
}
