// Copyright (C) 2026 JKX
static void BindSetup( const jkx::controls_t &state ) {
	idUserInterface &doc = *state.document;
	doc.SetStateBool( "driver", state.setup.driver );
	if ( state.setup.driver ) {
		doc.SetStateBool( "driverHover", state.pointer && state.setup.driverFocus );
	}
	doc.SetStateFloat( "setup", state.setup.page );
	if ( state.setup.page == jkx::SetupModsPage ) {
		const jkx::setupPage_t &s = state.setup;
		doc.SetStateFloat( "modRow", s.modSelected - s.modFirst );
		doc.SetStateFloat( "modThumb", 213.0f + 126.0f * s.modFirst / ( s.LastModStart( ) ? s.LastModStart( ) : 1 ) );
	}
	const int focus = state.setup.focus;
	doc.SetStateFloat( "setupFocus", focus == 61 ? 50 : focus == 62 ? 51 : focus );
	// The PC menus use show highlightN on mouseEnter. These are separate
	// decorations, not the hit boxes or the indices of visible controls.
	const char	*strip	= state.pointer && focus >= 0 ? state.page->GetString( va( "setup%d_strip", focus ) ) : "";
	const idVec4 bounds = *strip ? state.page->GetVec4( va( "setup_%s", strip ) ) : vec4_zero;
	doc.SetStateBool( "setupStrip", bounds.z > 0 && bounds.w > 0 );
	if ( bounds.z > 0 && bounds.w > 0 ) {
		doc.SetStateFloat( "stripX", bounds.x );
		doc.SetStateFloat( "stripY", bounds.y );
		doc.SetStateFloat( "stripWidth", bounds.z );
		doc.SetStateFloat( "stripHeight", bounds.w );
	}
	doc.SetStateBool( "setupDirty", state.setup.modified );
	doc.SetStateBool( "setupAnisotropyVisible", !state.academy || state.multiplayer || jkx::SetupVisible( 40 ) );
	if ( state.setup.page == 2 ) {
		float value = 0;
		if ( jkx::ReadSetupOption( 36, value ) ) {
			doc.SetStateFloat( "setupBrightness", value );
		}
		if ( state.academy && jkx::ReadSetupOption( 40, value ) ) {
			doc.SetStateFloat( "setupAnisotropy", value );
		}
	}
	if ( state.setup.page == 3 ) {
		doc.SetStateBool( "setupEax", jkx::SetupEaxVisible( ) );
		static const char *const names[] = { "setupEffects", "setupMusic", "setupVoice" };
		for ( int i = 0; i < 3; ++i ) {
			float gain = 0;
			if ( jkx::ReadSetupSound( i + 6, gain ) ) {
				doc.SetStateFloat( names[ i ], gain );
			}
		}
	}
}

struct driverLine_t {
	controlLabels_t &labels;
	idVec4 color;
	int	   face;
	float  scale;

	void operator( )( const char *role, const char *text, float x, float y, float width, int height ) const {
		labels( role, text, x, y, width, color, face, scale, 0, y, y + height, false );
	}
};

static void DrawDriver( const jkx::controls_t &state, int time, controlLabels_t &labels ) {
	const idDict &page = *state.page;
	const idVec4  done = page.GetVec4( "driver_done_rect" );
	const idVec4  tint =
		state.setup.driverFocus ? colorWhite * jkx::MenuFocusPulse( time ) : page.GetVec4( "driver_done_forecolor" );
	labels( "driverDone", common->GetLocalizedString( page.GetString( "driver_done_text" ) ),
			done.x + page.GetFloat( "driver_done_textalignx" ), done.y + page.GetFloat( "driver_done_textaligny" ),
			done.z, tint, page.GetInt( "driver_done_font" ), page.GetFloat( "driver_done_textscale" ),
			page.GetInt( "driver_done_textalign" ), done.y, done.y + done.w, false );

	const glconfig_t  &config  = renderSystem->GetGLConfig( );
	const idVec4	   rect	   = page.GetVec4( "driver_info_rect" );
	const float		   x	   = rect.x + ( state.multiplayer ? 2 : 0 );
	const float		   top	   = rect.y + page.GetFloat( "driver_info_textaligny" );
	const float		   scale   = page.GetFloat( "driver_info_textscale" );
	const int		   face	   = page.GetInt( "driver_info_font" );
	const idVec4	   color   = page.GetVec4( "driver_info_forecolor" );
	const bool		   gl	   = config.glVersion > 0;
	const char		  *vendor  = config.vendor_string ? config.vendor_string : "";
	const char		  *version = config.version_string ? config.version_string : "";
	const char		  *device  = config.renderer_string ? config.renderer_string : "";
	const driverLine_t line	   = { labels, color, face, scale };
	line( "vendor", gl ? va( "GL_VENDOR: %s", vendor ) : vendor, x, top, rect.z, 15 );
	line( "version", va( "%s%s: %s", gl ? "GL_VERSION: " : "", version, device ), x, top + 15, rect.z, 15 );
	// Other backends can publish compatibility bit depths in glconfig_t.
	// Only present a GL pixel format or GL extensions for a real GL context.
	if ( !gl ) {
		return;
	}
	idStr format = common->GetLocalizedString( "#str_989925" );
	format.Replace( "{c}", va( "%d", config.colorBits ) );
	format.Replace( "{d}", va( "%d", config.depthBits ) );
	format.Replace( "{s}", va( "%d", config.stencilBits ) );
	if ( state.multiplayer ) {
		line( "format", va( "GL_PIXELFORMAT: %s", format.c_str( ) ), x, top + 30, rect.z, 15 );
	} else {
		line( "formatTitle", "GL_PIXELFORMAT:", x, top + 30, rect.z, 15 );
		line( "format", format.c_str( ), x, top + 45, rect.z, 15 );
	}

	// Limit by visible cells as in the OpenJK GL info correction. Never
	// collect the driver's entire extension string into Raven's fixed array.
	const int	columns = state.multiplayer ? 2 : 1;
	const int	step	= state.multiplayer ? 11 : 16;
	const int	rows	= jkx::DriverRows( state.multiplayer, int( rect.w ) );
	const char *at		= config.extensions_string;
	char		extension[ 256 ];
	for ( int i = 0; i < rows * columns; ++i ) {
		if ( !jkx::NextDriverExtension( at, extension, sizeof( extension ) ) ) {
			break;
		}
		const float left = i % columns ? rect.x + rect.z * .5f : x;
		line( va( "extension%d", i ), extension, left, top + ( state.multiplayer ? 45 : 60 ) + step * ( i / columns ),
			  rect.z / columns, step );
	}
}

static void DrawVideoWarning( const jkx::controls_t &state, int time, controlLabels_t &labels ) {
	const idDict &page	  = *state.page;
	const char	 *slots[] = { "vidwarn_title", "vidwarn_text1", "vidwarn_text2", "vidwarn_yes", "vidwarn_no" };
	for ( int i = 0; i < 5; ++i ) {
		const idStr	 slot  = slots[ i ];
		const idVec4 rect  = page.GetVec4( slot + "_rect" );
		const float	 y	   = rect.y + page.GetFloat( slot + "_textaligny" );
		idVec4		 color = page.GetVec4( slot + "_forecolor", "1 1 1 1" );
		if ( i >= 3 && state.setup.focus == i + 29 ) {
			color			 = page.GetVec4( "vidwarn_focuscolor", "1 1 1 1" ) * jkx::MenuFocusPulse( time );
			const char *desc = page.GetString( slot + "_desc" );
			if ( *desc ) {
				const float top = page.GetFloat( "vidwarn_descy" );
				labels( "warningHelp", common->GetLocalizedString( desc ), page.GetFloat( "vidwarn_descx" ), top, 510,
						page.GetVec4( "vidwarn_desccolor" ), 1, page.GetFloat( "vidwarn_descscale" ), 1, top, top + 24,
						false );
			}
		}
		labels( slots[ i ], common->GetLocalizedString( page.GetString( slot + "_text" ) ),
				rect.x + page.GetFloat( slot + "_textalignx" ), y, rect.z, color, page.GetInt( slot + "_font" ),
				page.GetFloat( slot + "_textscale" ), page.GetInt( slot + "_textalign" ), y, y + 24, false );
	}
}

static void DrawSetup( const jkx::controls_t &state, int menuTime, controlLabels_t &labels ) {
	const idDict &page = *state.page;
	for ( int row = 0; row < jkx::SetupFocusRows; ++row ) {
		if ( !jkx::SetupVisible( row ) ) {
			continue;
		}
		const idStr slot = row == 34 ? "setup_back" : va( "setup%d", row );
		if ( row == jkx::SetupModsList ) {
			const idVec4 list = page.GetVec4( slot + "_rect" );
			for ( int line = 0; line < jkx::SetupModLines && state.setup.modFirst + line < state.modNames.Num( );
				  ++line ) {
				const float top = list.y + 2 + line * 16;
				labels( va( "mod%d", line ), state.modNames[ state.setup.modFirst + line ].c_str( ), list.x + 3, top,
						280, page.GetVec4( slot + "_forecolor" ), page.GetInt( slot + "_font" ),
						page.GetFloat( slot + "_textscale" ), 0, top, top + 16, false );
			}
			continue;
		}
		const char *text = page.GetString( slot + "_text" );
		if ( !*text ) {
			continue;
		}
		const idVec4 rect	 = page.GetVec4( slot + "_rect" );
		const float	 offset	 = page.GetFloat( slot + "_textalignx" );
		const float	 x		 = rect.x + offset;
		const float	 y		 = rect.y + page.GetFloat( slot + "_textaligny" );
		const float	 scale	 = page.GetFloat( slot + "_textscale" );
		const int	 face	 = page.GetInt( slot + "_font" );
		const int	 align	 = page.GetInt( slot + "_textalign" );
		const bool	 enabled = jkx::SetupEnabled( row );
		const bool	 multi	 = jkx::MenuEqual( page.GetString( slot + "_type" ), "multi" );
		idVec4		 color	 = page.GetVec4( slot + "_forecolor", "1 1 1 1" );
		if ( !color.w ) {
			color.w = 1;
		}
		if ( !enabled && ( multi || row < 5 || row == 41 ) ) {
			color *= .5f;
		} else if ( row == state.setup.focus ) {
			color					= page.GetVec4( "setup_focuscolor", "1 1 1 1" ) * jkx::MenuFocusPulse( menuTime );
			const char *description = page.GetString( slot + "_desc" );
			if ( *description ) {
				const float top = page.GetFloat( "setup_descy" );
				labels( "setupHelp", common->GetLocalizedString( description ), page.GetFloat( "setup_descx" ), top,
						510, page.GetVec4( "setup_desccolor", "1 1 1 1" ), 2, page.GetFloat( "setup_descscale" ),
						page.GetInt( "setup_descalignment" ), top, top + 24, false );
			}
		} else if ( ( row < 5 && row == state.setup.page - 1 ) ||
					( row == jkx::SetupModsTab && state.setup.page == jkx::SetupModsPage ) ) {
			color = colorWhite;
		}
		const float width = multi && offset > 0 ? offset : rect.z > 0 ? rect.z : 500;
		labels( slot, common->GetLocalizedString( text ), x, y, width, color, face, scale, align, y, y + 24, false );
		const char *second = page.GetString( slot + "_text2" );
		if ( *second ) {
			const float top = y + page.GetFloat( slot + "_text2aligny" );
			labels( slot + "Second", common->GetLocalizedString( second ), x + page.GetFloat( slot + "_text2alignx" ),
					top, width, color, face, scale, align, top, top + 24, false );
		}
		if ( !multi || !enabled ) {
			continue;
		}
		const int	index = jkx::SetupChoice( row );
		const char *value = nullptr;
		if ( row == 51 || row == 62 ) {
			value = common->GetLocalizedString( va( "#str_%d", 989910 + state.setup.language ) );
		} else if ( index >= 0 ) {
			value = common->GetLocalizedString( page.GetString( va( "setup%d_choice%d_text", row, index ) ) );
		} else if ( row == 19 ) {
			value = va( "%d x %d", state.setup.video.width, state.setup.video.height );
		}
		if ( value ) {
			labels( slot + "Value", value, x + 8, y, rect.z - offset - 8, color, face, scale, 0, y, y + 24, false );
		}
	}
}
