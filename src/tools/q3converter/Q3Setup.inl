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
										 "vidrestart_no" };
	const idStr				 name	 = item.GetString( "name" );
	// Both titles reuse video_mode for the anisotropy slider on Video 2.
	if ( !name.Icmp( "video_mode" ) && idStr::Icmp( item.GetString( "group" ), "video" ) ) {
		return -1;
	}
	for ( int i = 0; i < 34; ++i ) {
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
	if ( SetupRow( item ) < 0 ) {
		// The main menu reader will skip the unrelated list's braced body.
		return true;
	}
	if ( !lexer.CheckTokenString( "{" ) ) {
		return false;
	}
	int count = 0;
	while ( !lexer.CheckTokenString( "}" ) ) {
		idToken label, value;
		if ( count >= 32 || !lexer.ReadToken( &label ) || label[ 0 ] != '@' ||
			 ( strings && !lexer.CheckTokenString( "," ) ) || !lexer.ReadToken( &value ) ) {
			return false;
		}
		if ( strings ) {
			if ( value != "GL_LINEAR_MIPMAP_NEAREST" && value != "GL_LINEAR_MIPMAP_LINEAR" ) {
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
	if ( target.Icmp( "sidebutton_glow" ) && target.Icmp( "button_glow2" ) &&
		 ( target.Icmp( "button_glow" ) || idStr::Icmp( item.GetString( "name" ), "backbutton" ) ) ) {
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

static bool SetupSlot( const idStr &title, const idDict &item, idDict &page, idStrList &labels, idStr &slot,
					   bool &button ) {
	const idStr name  = item.GetString( "name" );
	const idStr group = item.GetString( "group" );
	const int	row	  = SetupRow( item );
	if ( row < 0 && name.Icmp( "backbutton" ) ) {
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
		}
		if ( !slot.IsEmpty( ) ) {
			// A border insets item content, not the backing panel itself.
			page.SetVec4( slot, MenuScreenRect( page.GetVec4( "rect" ), item.GetVec4( "rect" ),
												page.GetInt( "border" ) ? page.GetFloat( "bordersize", "1" ) : 0, 0 ) );
			const char *fields[] = { "border", "backcolor", "bordercolor", "forecolor", "style" };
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
	if ( item.FindKey( "glow" ) ) {
		page.SetVec4( slot + "_button", MenuScreenRect( page.GetVec4( "rect" ), item.GetVec4( "glow" ), 0, 0 ) );
	}
	const idStr type = item.GetString( "type" );
	page.Set( slot + "_group", group );
	if ( item.FindKey( "text2" ) ) {
		idStr label = item.GetString( "text2" );
		if ( !label.StripLeadingOnce( "@" ) ) {
			return false;
		}
		const int index = ControlsLabelBase( title ) + controlsBankSize * CONTROL_SETUP + labels.AddUnique( label );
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
		if ( !count ) {
			return false;
		}
		page.Set( slot + "_type", "multi" );
		page.SetInt( slot + "_count", count );
		for ( int i = 0; i < count; ++i ) {
			const idStr key	  = va( "choice%d", i );
			idStr		label = item.GetString( key + "_text" );
			if ( !label.StripLeadingOnce( "@" ) ) {
				return false;
			}
			const int index = ControlsLabelBase( title ) + controlsBankSize * CONTROL_SETUP + labels.AddUnique( label );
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
	for ( int i = 0; i < 34; ++i ) {
		if ( ( i == 8 && !academy && multiplayer ) || ( i == 13 && !( academy && multiplayer ) ) ||
			 ( i == 18 && academy ) ) {
			continue;
		}
		if ( !page.FindKey( va( "setup%d_text", i ) ) ) {
			common->Warning( "jkxQ3Convert: missing Setup item %d in %s", i, source );
			return false;
		}
	}
	page.SetInt( "setup_count", 34 );
	return page.FindKey( "setup_panel" ) && page.FindKey( "setup_eax" ) && page.FindKey( "setup_defaults" ) &&
		   page.FindKey( "setup_restart" ) && ( !multiplayer || page.FindKey( "setup_background" ) );
}
