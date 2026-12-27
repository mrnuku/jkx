static void BindSetup( const jkx::controls_t &state ) {
	idUserInterface &doc = *state.document;
	doc.SetStateFloat( "setup", state.setup.page );
	doc.SetStateFloat( "setupFocus", state.setup.focus );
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
		float eax = 0;
		doc.SetStateBool( "setupEax", jkx::ReadSetupSound( 10, eax ) && eax > 0 );
		static const char *const names[] = { "setupEffects", "setupMusic", "setupVoice" };
		for ( int i = 0; i < 3; ++i ) {
			float gain = 0;
			if ( jkx::ReadSetupSound( i + 6, gain ) ) {
				doc.SetStateFloat( names[ i ], gain );
			}
		}
	}
}

static void DrawSetup( const jkx::controls_t &state, int menuTime ) {
	const idDict &page = *state.page;
	for ( int row = 0; row < jkx::SetupRows; ++row ) {
		if ( !state.setup.Visible( row, state.academy, state.multiplayer ) ) {
			continue;
		}
		const idStr slot = row == 34 ? "setup_back" : va( "setup%d", row );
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
				SetupTextMP( common->GetLocalizedString( description ), page.GetFloat( "setup_descx" ), top, 510,
							 page.GetVec4( "setup_desccolor", "1 1 1 1" ), 2, page.GetFloat( "setup_descscale" ),
							 page.GetInt( "setup_descalignment" ), top, top + 24, false );
			}
		} else if ( row == state.setup.page - 1 ) {
			color = colorWhite;
		}
		const float width = multi && offset > 0 ? offset : rect.z > 0 ? rect.z : 500;
		SetupTextMP( common->GetLocalizedString( text ), x, y, width, color, face, scale, align, y, y + 24, false );
		const char *second = page.GetString( slot + "_text2" );
		if ( *second ) {
			const float top = y + page.GetFloat( slot + "_text2aligny" );
			SetupTextMP( common->GetLocalizedString( second ), x + page.GetFloat( slot + "_text2alignx" ), top, width,
						 color, face, scale, align, top, top + 24, false );
		}
		if ( !multi || !enabled ) {
			continue;
		}
		const int	index = jkx::SetupChoice( row );
		const char *value = nullptr;
		if ( row == 51 ) {
			value = common->GetLocalizedString( va( "#str_%d", 989910 + state.setup.language ) );
		} else if ( index >= 0 ) {
			value = common->GetLocalizedString( page.GetString( va( "setup%d_choice%d_text", row, index ) ) );
		} else if ( row == 19 ) {
			value = va( "%d x %d", state.setup.video.width, state.setup.video.height );
		}
		if ( value ) {
			SetupTextMP( value, x + 8, y, rect.z - offset - 8, color, face, scale, 0, y, y + 24, false );
		}
	}
}
