// Copyright (C) 2026 JKX
// The PC setup menus share control names, but group membership, available
// values, confirmation text and even the row order vary by title and mode.
static int SetupRow( const idDict &item ) {
	static const char *const names[] = { "video1menubutton",
										 "video2menubutton",
										 "soundmenubutton",
										 "gameoptionmenubutton",
										 "gamedefaultsmenubutton",
										 "setup_title",
										 "effects_volume",
										 "music_volume",
										 "voice_volume",
										 "sound_quality",
										 "eax",
										 NULL,
										 NULL,
										 NULL,
										 NULL,
										 "default_yes",
										 "default_no",
										 "graphics",
										 "gl_extensions",
										 "video_mode",
										 "color_depth",
										 "fullscreen",
										 "geometric_detail",
										 "texture_detail",
										 "texture_quality",
										 "texture_filter",
										 "simple_shaders",
										 "video_sync",
										 "applyChanges",
										 "compress_textures",
										 "vidrestart_text1",
										 "vidrestart_text2",
										 "vidrestart_yes",
										 "vidrestart_no",
										 NULL,
										 "bright_text",
										 "brightness",
										 "dynamic_light",
										 "shadows",
										 "wall_marks",
										 NULL,
										 "advancedvideo",
										 "dynamic_glow",
										 "light_flares",
										 "draw_crosshair",
										 "identifytarget",
										 "slowmo",
										 "force3rd",
										 "force1st",
										 "dismemberment",
										 "weaponswayon",
										 "text",
										 "voice",
										 NULL,
										 "langapply",
										 "footsteps",
										 "forcemodels",
										 "defermodels",
										 "teamchatsonly",
										 "simpleitems",
										 "teamoverlay",
										 "weaponswayoff",
										 NULL };
	const idStr				 name	 = item.GetString( "name" );
	// Both titles reuse video_mode for anisotropy, and voice for subtitles.
	if ( !name.Icmp( "video_mode" ) && !idStr::Icmp( item.GetString( "group" ), "video2" ) ) {
		return 40;
	}
	if ( !name.Icmp( "voice" ) && !idStr::Icmp( item.GetString( "cvar" ), "g_subtitles" ) ) {
		return 53;
	}
	if ( !name.Icmp( "text" ) && item.GetInt( "hidecvar" ) == 1 ) {
		return 62;
	}
	if ( !name.Icmp( "modsmenubutton" ) ) {
		return 63;
	}
	if ( !idStr::Icmp( item.GetString( "group" ), "mods" ) ) {
		if ( !name.Icmp( "serverinfo" ) ) {
			return 64;
		}
		if ( !name.Icmp( "loadmod" ) ) {
			return 65;
		}
	}
	for ( int i = 0; i < 63; ++i ) {
		if ( names[ i ] && !name.Icmp( names[ i ] ) ) {
			return i;
		}
	}
	if ( !name.Icmp( "playerconfigtitle" ) ) {
		return 5;
	}
	if ( !name.Icmp( "default_no_button" ) && item.FindKey( "text" ) ) {
		return 16;
	}
	if ( !name.Icmp( "options" ) && !idStr::Icmp( item.GetString( "group" ), "defaults" ) ) {
		const idStr label = item.GetString( "text" );
		if ( label.Find( "_WARNING" ) >= 0 ) {
			return 11;
		}
		if ( label.Find( "_VID_RESTART3" ) >= 0 ) {
			return 14;
		}
		return label.Find( "_TO_THEIR_FACTORY_SETTINGS" ) >= 0 ? 13 : 12;
	}
	return -1;
}

static bool SetupChoices( idLexer &lexer, idDict &item, bool strings ) {
	const int row = SetupRow( item );
	if ( row < 0 ) {
		// The main menu reader will skip the unrelated list's braced body.
		return true;
	}
	// Academy obtains text languages from the installed language feeder.
	if ( row == 51 && strings && lexer.CheckTokenString( "feeder" ) ) {
		return item.GetInt( "feeder" ) == 23 || item.GetInt( "feeder" ) == 40;
	}
	if ( !lexer.CheckTokenString( "{" ) ) {
		return false;
	}
	int count = 0;
	while ( !lexer.CheckTokenString( "}" ) ) {
		idToken label, value;
		if ( count >= 32 || !lexer.ReadToken( &label ) || label.IsEmpty( ) ||
			 ( label[ 0 ] != '@' && row != 38 && row != 51 && row != 52 && row != 62 ) ) {
			return false;
		}
		// Voice choices may omit commas or use them only after a quoted name.
		if ( strings ) {
			lexer.CheckTokenString( "," );
		}
		if ( !lexer.ReadToken( &value ) ) {
			return false;
		}
		if ( strings ) {
			if ( row == 52 ) {
				if ( value != "english" && value != "francais" && value != "deutsch" && value != "espanol" ) {
					return false;
				}
			} else if ( value != "GL_LINEAR_MIPMAP_NEAREST" && value != "GL_LINEAR_MIPMAP_LINEAR" ) {
				return false;
			}
			lexer.CheckTokenString( "," );
		} else if ( !value.IsNumeric( ) ) {
			return false;
		}
		item.Set( va( "choice%d_text", count ), label );
		item.Set( va( "choice%d_value", count ), value );
		++count;
	}
	item.SetInt( "count", count );
	return count > 0;
}

// Academy SP positions shared highlights in mouseEnter instead of declaring
// one image per tab. Parse just the authored rectangle, never run UI scripts.
static bool SetupGlow( idLexer &lexer, idDict &item ) {
	idToken target;
	if ( !lexer.ReadToken( &target ) ) {
		return false;
	}
	const idStr name = item.GetString( "name" );
	if ( target.Icmp( "sidebutton_glow" ) && target.Icmp( "button_glow2" ) &&
		 ( target.Icmp( "button_glow" ) || ( name.Icmp( "backbutton" ) && name.Icmp( "advancedvideo" ) ) ) ) {
		return true;
	}
	idVec4 rect;
	for ( int i = 0; i < 4; ++i ) {
		idToken value;
		if ( !lexer.ReadToken( &value ) || !value.IsNumeric( ) ) {
			return false;
		}
		rect[ i ] = atof( value );
	}
	item.SetVec4( "glow", rect );
	return true;
}

static bool SetupSlot( const idStr &title, const idDict &item, idDict &page, idStrList *labels, idStr &slot,
					   bool &button ) {
	const idStr name  = item.GetString( "name" );
	const idStr group = item.GetString( "group" );
	const int	row	  = SetupRow( item );
	if ( !name.Icmpn( "highlight", 9 ) && !group.Icmp( "highlights" ) && item.FindKey( "rect" ) ) {
		const float border = page.GetInt( "border" ) ? page.GetFloat( "bordersize", "1" ) : 0;
		page.SetVec4( "setup_" + name, MenuScreenRect( page.GetVec4( "rect" ), item.GetVec4( "rect" ), border, 0 ) );
		return true;
	}
	if ( row < 0 && name.Icmp( "backbutton" ) ) {
		if ( !name.Icmp( "advancedvideobutton_glow" ) ) {
			slot   = "setup41";
			button = true;
			return true;
		}
		static const char *const glows[] = { "video1button_glow",
											 "video2button_glow",
											 "soundbutton_glow",
											 "gameoptionsbutton_glow",
											 "gamedefaultsbutton_glow",
											 "default_yes_button",
											 "default_no_button",
											 "applybutton_glow",
											 "vidrestart_yes_button",
											 "vidrestart_no_button",
											 NULL };
		static const int		 rows[]	 = { 0, 1, 2, 3, 4, 15, 16, 28, 32, 33 };
		for ( int i = 0; glows[ i ]; ++i ) {
			if ( !name.Icmp( glows[ i ] ) ) {
				slot   = va( "setup%d", rows[ i ] );
				button = true;
				return true;
			}
		}
		if ( !name.Icmp( "background_pic" ) ) {
			slot = "setup_background";
		} else if ( !name.Icmp( "setup_background" ) ) {
			slot = "setup_panel";
		} else if ( !name.Icmp( "vidrestart_background" ) ) {
			slot = group.Icmp( "defaults" ) ? "setup_restart" : "setup_defaults";
		} else if ( !name.Icmp( "eax_icon" ) ) {
			slot = "setup_eax";
		} else if ( !name.Icmp( "gamma_text" ) ) {
			slot = "setup_gamma";
		}
		if ( !slot.IsEmpty( ) ) {
			// A border insets item content, not the backing panel itself.
			page.SetVec4( slot, MenuScreenRect( page.GetVec4( "rect" ), item.GetVec4( "rect" ),
												page.GetInt( "border" ) ? page.GetFloat( "bordersize", "1" ) : 0, 0 ) );
			const char *fields[] = { "border", "backcolor", "bordercolor", "forecolor",
									 "style",  "cvartest",	"hidecvar" };
			for ( const char *key : fields ) {
				if ( item.FindKey( key ) ) {
					page.Set( slot + "_" + key, item.GetString( key ) );
				}
			}
			slot.Clear( );
		}
		return true;
	}
	slot = row < 0 ? "setup_back" : va( "setup%d", row );
	if ( item.FindKey( "strip" ) ) {
		page.Set( slot + "_strip", item.GetString( "strip" ) );
	}
	if ( item.FindKey( "glow" ) ) {
		page.SetVec4( slot + "_button", MenuScreenRect( page.GetVec4( "rect" ), item.GetVec4( "glow" ), 0, 0 ) );
	}
	const idStr			 type = item.GetString( "type" );
	const controlsBank_t bank = row >= 35 ? CONTROL_OPTIONS : CONTROL_SETUP;
	page.Set( slot + "_group", group );
	const char *conditions[] = { "cvartest", "hidecvar", "showcvar", "enablecvar", "disablecvar", "feeder" };
	for ( const char *key : conditions ) {
		if ( item.FindKey( key ) ) {
			page.Set( slot + "_" + key, item.GetString( key ) );
		}
	}
	if ( item.FindKey( "text2" ) ) {
		idStr label = item.GetString( "text2" );
		if ( !label.StripLeadingOnce( "@" ) ) {
			return false;
		}
		const int index = ControlsLabelBase( title ) + controlsBankSize * bank + labels[ bank ].AddUnique( label );
		page.Set( slot + "_text2", va( "#str_%d", index ) );
		page.Set( slot + "_text2alignx", item.GetString( "text2alignx", "0" ) );
		page.Set( slot + "_text2aligny", item.GetString( "text2aligny", "0" ) );
	}
	if ( !type.Icmp( "ITEM_TYPE_SLIDER" ) ) {
		page.Set( slot + "_type", "slider" );
		page.Set( slot + "_min", item.GetString( "min" ) );
		page.Set( slot + "_max", item.GetString( "max" ) );
		page.Set( slot + "_default", item.GetString( "default" ) );
	} else if ( !type.Icmp( "ITEM_TYPE_MULTI" ) ) {
		const int count = item.GetInt( "count" );
		if ( !count && !( row == 51 && item.GetInt( "feeder" ) ) ) {
			return false;
		}
		page.Set( slot + "_type", "multi" );
		page.SetInt( slot + "_count", count );
		for ( int i = 0; i < count; ++i ) {
			const idStr			 key	= va( "choice%d", i );
			idStr				 label	= item.GetString( key + "_text" );
			const controlsBank_t choice = label.StripLeadingOnce( "@" ) ? bank : CONTROL_LITERAL;
			const int			 index =
				ControlsLabelBase( title ) + controlsBankSize * choice + labels[ choice ].AddUnique( label );
			page.Set( slot + "_" + key + "_text", va( "#str_%d", index ) );
			page.Set( slot + "_" + key + "_value", item.GetString( key + "_value" ) );
		}
	} else {
		page.Set( slot + "_type", type.Icmp( "ITEM_TYPE_BUTTON" ) ? "text" : "button" );
	}
	if ( item.FindKey( "cvar" ) ) {
		page.Set( slot + "_command", item.GetString( "cvar" ) );
	}
	return true;
}

static bool SetupComplete( const idStr &title, const char *source, idDict &page, bool multiplayer ) {
	const bool academy = title == "jk3";
	for ( int i = 0; i < 63; ++i ) {
		if ( ( i == 8 && !academy && multiplayer ) || ( i == 13 && !( academy && multiplayer ) ) ||
			 ( i == 18 && academy ) || i == 34 ||
			 ( ( i == 38 || i == 41 || i == 46 || i == 48 || i == 49 || i == 53 ) && multiplayer ) ||
			 ( ( i == 42 || i == 43 ) && ( !academy || multiplayer ) ) || ( i == 47 && ( academy || multiplayer ) ) ||
			 ( i == 54 && !academy && !multiplayer ) || ( i == 55 && !academy ) ||
			 ( i >= 56 && i <= 60 && !multiplayer ) || ( i == 62 && academy ) ) {
			continue;
		}
		if ( !page.FindKey( va( "setup%d_text", i ) ) ) {
			common->Warning( "jkxQ3Convert: missing Setup item %d in %s", i, source );
			return false;
		}
	}
	if ( academy && !multiplayer &&
		 ( !page.FindKey( "setup63_defer" ) || page.GetInt( "setup64_feeder" ) != 9 ||
		   !page.FindKey( "setup65_text" ) ) ) {
		common->Warning( "jkxQ3Convert: incomplete Mods page in %s", source );
		return false;
	}
	page.SetInt( "setup_count", academy && !multiplayer ? 66 : 63 );
	return page.FindKey( "setup_panel" ) && page.FindKey( "setup_eax" ) && page.FindKey( "setup_defaults" ) &&
		   page.FindKey( "setup_restart" ) && ( !multiplayer || page.FindKey( "setup_background" ) );
}

static void DriverSlot( const idStr &name, idStr &slot, bool &button ) {
	button = false;
	if ( !name.Icmp( "driver_background" ) ) {
		slot   = "driver";
		button = true;
	} else if ( !name.Icmp( "driver_done" ) || !name.Icmp( "driver_done_button" ) ) {
		slot   = "driver_done";
		button = !name.Icmp( "driver_done_button" );
	} else if ( !name.Icmp( "game_version" ) ) {
		slot = "driver_info";
	} else if ( !name.Icmp( "advancedvideo" ) || !name.Icmp( "advancedvideobutton_glow" ) ) {
		slot   = "driver_open";
		button = !name.Icmp( "advancedvideobutton_glow" );
	}
}

// Preserve the suspension point. Academy SP plays the Options cue in the
// deferred tail, while the other tabs play before testing VideoSetup.
static bool SetupAction( idLexer &lexer, const idStr &token, idDict &data, const idStr &prefix, bool warning ) {
	idToken target, value;
	if ( token == "defer" ) {
		if ( !lexer.ReadToken( &target ) || target.Icmp( "VideoSetup" ) || !lexer.ReadToken( &value ) ||
			 ( value.Icmp( "videowarningMenu" ) && value.Icmp( "ingamevideowarningMenu" ) ) ) {
			return false;
		}
		data.Set( prefix + "defer", value );
	} else if ( token == "play" && data.FindKey( prefix + "defer" ) ) {
		data.SetBool( prefix + "playAfterDefer", true );
	} else if ( token == "setcvar" ) {
		if ( !lexer.ReadToken( &target ) || !lexer.ReadToken( &value ) ) {
			return false;
		}
		if ( !target.Icmp( "ui_r_modified" ) ) {
			data.SetBool( prefix + "modified", value == "1" );
		}
	} else if ( !warning && token == "setfocus" ) {
		if ( !lexer.ReadToken( &target ) ) {
			return false;
		}
		idDict focus;
		focus.Set( "name", target );
		const int row = SetupRow( focus );
		if ( row < 0 ) {
			return false;
		}
		data.SetInt( prefix == "onopen_" ? "focus" : ( prefix + "focus" ).c_str( ), row );
	} else if ( warning && token == "rundeferred" ) {
		data.SetBool( prefix + "runDeferred", true );
	} else if ( warning && token == "uiscript" ) {
		if ( !lexer.ReadToken( &target ) ) {
			return false;
		}
		target.ToLower( );
		if ( target == "setvid1data" || target == "updatevideosetup" ) {
			data.Set( prefix + "apply", target );
		} else if ( target == "getvid1data" ) {
			data.SetBool( prefix + "reset", true );
		}
	} else if ( warning && token == "open" ) {
		if ( !lexer.ReadToken( &target ) || ( target.Icmp( "setupMenu" ) && target.Icmp( "ingameSetupMenu" ) ) ) {
			return false;
		}
		data.Set( prefix + "open", target );
	}
	return true;
}

static void SetupActionFields( const idDict &item, idDict &page, const idStr &slot ) {
	const char *fields[] = { "defer", "playAfterDefer", "modified", "runDeferred", "reset", "open", "apply", "focus" };
	for ( const char *field : fields ) {
		if ( item.FindKey( field ) ) {
			page.Set( slot + "_" + field, item.GetString( field ) );
		}
	}
}

// Menu_PostParse resets fullscreen warning windows before adding the
// parent border. In both SP menus the authored client rects already
// place the panel relative to the screen.
static void VideoWarningSlot( const idStr &name, idStr &slot, bool &button ) {
	if ( name == "warn_background" ) {
		slot   = "vidwarn";
		button = true;
	} else if ( name == "vidwarn_title" || name == "vidwarn_text1" || name == "vidwarn_text2" ||
				name == "vidwarn_yes" || name == "vidwarn_no" ) {
		slot = name;
	} else if ( name == "vidwarn_yes_button" || name == "vidwarn_no_button" ) {
		slot   = name.Left( name.Length( ) - 7 );
		button = true;
	}
}
