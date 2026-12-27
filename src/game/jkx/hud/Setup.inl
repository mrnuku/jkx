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

static bool OpenSetup( ) {
	if ( controls.page->GetInt( "setup_count" ) != SetupRows ) {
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
	s.driver		   = false;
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

static void OpenDriver( ) {
	setupPage_t &s = controls.setup;
	if ( !controls.page->FindKey( "driver_info_rect" ) || !controls.page->FindKey( "driver_done_text" ) ) {
		return;
	}
	controls.dragging = false;
	s.driver		  = true;
	s.driverFocus	  = false;
	s.focus			  = controls.academy ? 1 : -1;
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
	if ( row == 41 || row == 51 || row == 54 ) {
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
		"in_joystickDeadZone\nreset r_gamma\nreset image_anisotropy\nreset g_decals\nreset g_classicDynamicLights\n"
		"reset ui_disableWeaponSway\nreset cg_saberAutoThird\nreset cg_gunAutoFirst\nreset cg_drawCrosshair\n"
		"reset cg_crosshairIdentifyTarget\nreset cg_drawCrosshairNames\nreset cg_footsteps\nreset "
		"g_subtitles\ns_restart\nvid_restart\n" );
}

static void ChangeSetup( int row, int step, bool mouse, bool press = false ) {
	setupPage_t &s = controls.setup;
	if ( row == 51 ) {
		SetupActionCue( row );
		s.language = StepControl( s.language, step, SetupLanguageCount );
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
			if ( row >= 35 ) {
				SetSetupOption( row, float( value ) );
			}
			return;
	}
	s.video.preset = 4;
}

static bool SetupInput( const char *op ) {
	if ( controls.setup.driver ) {
		DriverInput( op );
		return true;
	}
	setupPage_t &s	   = controls.setup;
	const bool	 move  = MenuEqual( op, "move" );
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
		ChangeSetup( s.focus, 0, true );
		return true;
	}
	controls.dragging = false;
	if ( move || click || right || middle ) {
		controls.pointer = true;
		controls.row	 = -1;
		s.focus			 = -1;
		for ( int i = 0; i < SetupRows; ++i ) {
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
				BackSetup( );
			}
			return true;
		}
	}
	const bool up = MenuEqual( op, "up" ) || wheelUp;
	if ( up || MenuEqual( op, "down" ) || MenuEqual( op, "wheeldown" ) ) {
		controls.row	 = -1;
		controls.pointer = false;
		int order[ SetupRows ];
		for ( int i = 0; i < SetupRows; ++i ) {
			order[ i ] = SetupEnabled( i )
							 ? controls.page->FindKeyIndex( i == 34 ? "setup_back_group" : va( "setup%d_group", i ) )
							 : -1;
		}
		s.focus = SetupFocusStep( order, SetupRows, s.focus, up ? -1 : 1 );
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
	if ( !MenuEqual( controls.page->GetString( va( "setup%d_type", row ) ), "multi" ) &&
		 !MenuEqual( controls.page->GetString( va( "setup%d_type", row ) ), "slider" ) ) {
		SetupActionCue( row );
	}
	if ( row == 41 ) {
		OpenDriver( );
	} else if ( row < 5 ) {
		if ( s.page != row + 1 && s.video.Changed( s.original ) ) {
			BackSetup( );
			return true;
		}
		s.page	= row + 1;
		s.focus = s.page == 5 ? 16 : row;
	} else if ( row == 54 ) {
		ApplySetupLanguage( );
		s.focus = 51;
	} else if ( row == 15 ) {
		ResetSetup( );
	} else if ( row == 16 && controls.multiplayer ) {
		OpenSetup( );
	} else if ( row == 16 || row == 34 || row == 33 ) {
		BackSetup( );
	} else if ( row == 28 || row == 32 ) {
		ApplySetupVideo( );
	} else {
		ChangeSetup( row, 1, click || controls.pointer, click );
	}
	return true;
}
