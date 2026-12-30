// Copyright (C) 2026 JKX
static void BindStorage( const jkx::controls_t &controls ) {
	const jkx::storagePage_t &state = controls.storage;
	idUserInterface			 &doc	= *controls.document;
	doc.SetStateFloat( "storage", state.page );
	if ( !state.page ) {
		return;
	}
	const idVec4 rect = controls.page->GetVec4( va( "%s2_rect", state.Prefix( ) ) );
	doc.SetStateFloat( "storageFocus", controls.row - jkx::StorageFirst );
	const int pointer = controls.dragging && !state.capture.step ? controls.y - int( rect.y ) : -1;
	doc.SetStateFloat( "storageThumb", rect.y + jkx::StorageThumb( controls.academy, int( rect.w ), state.slots.Num( ),
																   state.first, pointer ) );
	doc.SetStateFloat( "storageRow", state.selection - state.first );
	doc.SetStateBool( "storageConfirm", state.confirm );
	doc.SetStateBool( "storageYes", state.yes );
	const char *preview = state.Selected( ) ? state.slots[ state.selection ].preview.c_str( ) : "";
	doc.SetStateBool( "storageHasPreview", *preview != 0 );
	doc.SetStateString( "storagePreview", *preview ? preview : "_white" );
}

static void DrawStorage( const jkx::controls_t &controls, int time, controlLabels_t &labels ) {
	const idDict			 &page	  = *controls.page;
	const jkx::storagePage_t &state	  = controls.storage;
	const int				  focus	  = controls.row - jkx::StorageFirst;
	const bool				  academy = controls.academy;
	const idVec4			  active  = colorWhite * jkx::MenuFocusPulse( time );
	const idVec4			  idle	  = academy ? idVec4( 1, .682f, 0, 1 ) : idVec4( .64f, .65f, 1, 1 );
	const idStr				  prefix  = state.Prefix( );
	if ( state.confirm && state.Selected( ) ) {
		const int x = academy ? 320 : 375;
		const int y = academy ? 384 : 380;
		const char *prompt = focus == 6 ? "#str_200252" : page.GetString( prefix + "5_text" );
		labels( "confirmTitle", common->GetLocalizedString( prompt ), x, 210, 300, colorWhite, 3, 1, 1, 210, 240,
				false );
		labels( "confirmSlot", state.slots[ state.selection ].label, x, 248, 300, idle, 2, .8f, 1, 248, 272, false );
		for ( int i = 0; i < 2; ++i ) {
			const int left = academy ? ( i ? 434 : 78 ) : ( i ? 375 : 245 );
			labels( i ? "confirmYes" : "confirmNo",
					common->GetLocalizedString( page.GetString( i ? "yes_text" : "no_text" ) ), left + 65, y, 130,
					int( state.yes ) == i ? active : idle, 3, 1, 1, y, y + 24, false );
		}
	}
	for ( int i = 0; i < Max( 7, page.GetInt( prefix + "_count" ) ); ++i ) {
		const bool	overwrite = i == 6 && state.page == 1;
		const idStr slot	  = va( "%s%d", overwrite ? "load" : state.Prefix( ), i );
		if ( ( state.confirm && i ) || !page.FindKey( slot + "_rect" ) ) {
			continue;
		}
		const idVec4 rect	= page.GetVec4( slot + "_rect" );
		const float	 x		= rect.x + page.GetFloat( slot + "_textalignx" );
		const float	 y		= rect.y + page.GetFloat( slot + "_textaligny" );
		const float	 bottom = rect.y + rect.w;
		const int	 face	= page.GetInt( slot + "_font" );
		const float	 scale	= page.GetFloat( slot + "_textscale" );
		const int	 align	= page.GetInt( slot + "_textalign" );
		idVec4		 color	= page.GetVec4( slot + "_forecolor", "1 1 1 1" );
		if ( color.w == 0 ) {
			color.w = 1;
		}
		if ( i == 2 ) {
			const int end = Min( state.slots.Num( ), state.first + jkx::StorageRows( academy ) );
			for ( int j = state.first; j < end; ++j ) {
				const float				  top  = rect.y + 1 + 16 * ( j - state.first );
				const jkx::storageSlot_t &save = state.slots[ j ];
				for ( int col = 0; col < 2; ++col ) {
					const idVec3 layout = page.GetVector( slot + ( col ? "_column1" : "_column0" ) );
					const float	 left	= rect.x + 5 + layout.x;
					labels( va( col ? "date%d" : "slot%d", j - state.first ), col ? save.date : save.label, left, top,
							Min( layout.z, rect.x + rect.z - 18 - left ),
							academy && j == state.selection ? colorWhite : color, face, scale, 0, top, top + 16,
							false );
				}
			}
			continue;
		}
		if ( i == 3 ) {
			if ( state.Selected( ) ) {
				// UI_ALLMAPS_SELECTION labels the thumbnail with the saved map,
				// independent of the player's editable save description.
				labels( "saveMap", state.slots[ state.selection ].map, rect.x, bottom, rect.z, color, face, scale, 0,
						bottom, bottom + 20, false );
			}
			continue;
		}
		const char *label = common->GetLocalizedString( overwrite ? "#str_200252" : page.GetString( slot + "_text" ) );
		if ( i == 1 ) {
			// Both SP versions pass the pixel width to Item_TextField_Paint.
			PaintEditField( labels, state.description, state.caret, state.editing && focus == i, state.overstrike, 0, 0,
							label, x, y, rect.z, bottom, focus == i ? active : color, face, scale, true );
			continue;
		}
		if ( i >= 4 && i <= 6 && !state.Enabled( i, academy ) ) {
			color *= .5f;
		} else if ( i == focus ) {
			color = active;
		}
		labels( va( "storage%d", i ), label, x, y, rect.z, color, face, scale, align, y, bottom, false );
	}
	if ( !state.confirm && focus >= 0 ) {
		const char *desc = page.GetString( va( "%s%d_desc", state.Prefix( ), focus ) );
		if ( *desc ) {
			const float y = page.GetFloat( prefix + "_descy" );
			labels( "storageHelp", common->GetLocalizedString( desc ), page.GetFloat( prefix + "_descx" ), y,
					academy ? 600 : 480, page.GetVec4( prefix + "_desccolor" ), 2,
					page.GetFloat( prefix + "_descscale" ), page.GetInt( prefix + "_descalignment" ), y, y + 22,
					false );
		}
	}
}
