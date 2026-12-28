// Copyright (C) 2026 JKX

// Menu_Paint visits the model at its authored index. Flush the RmlUi
// artwork and bitmap labels before the independent view, then collect
// foreground items such as charmenu_bottom over the moving character.
static void PaintSetupLayersMP( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu, int &previous,
								idList<int> &labels, idList<idVec4> &colors ) {
	const idDict &page = *setup.page;
	if ( setup.document ) {
		// Scrolling into a short last row or changing team can remove items.
		for ( int i = setup.layers; i < previous; ++i ) {
			setup.document->SetStateBool( va( "layer%d_visible", i ), false );
		}
		setup.document->StateChanged( gameLocal.realClientTime );
		setup.document->Redraw( gameLocal.realClientTime );
		renderSystem->SetUseUIViewportFor2D( true );
		for ( int i = 0; i < labels.Num( ); ++i ) {
			const idStr item = setup.Key( labels[ i ] );
			const idStr name = page.GetString( item + "_name" );
			if ( !name.Icmp( "effectfield" ) || !name.Icmp( "effectfield2" ) ) {
				SetupEffectMP( setup, menu, setup.Rect( item ), colors[ i ] );
				continue;
			}
			SetupLabelMP( setup, menu, item, colors[ i ], labels[ i ] == setup.focus && setup.Enabled( menu, item ) );
		}
	}
	previous	 = Min( setup.layers, 64 );
	setup.layers = 0;
	labels.SetNum( 0 );
	colors.SetNum( 0 );
}

static void DrawPlayerSetupMP( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu ) {
	const idDict &page		 = *setup.page;
	const int	  focus		 = menu.pointer ? setup.hover : setup.focus;
	const bool	  colorFocus = !menu.academy && !setup.Key( focus ).Icmp( "effectfield" );
	const idVec4  panel		 = page.GetVec4( "rect" );
	const int	  count		 = page.GetInt( "count" );
	const int	  interval	 = page.GetInt( "appearanceincrement" );
	const bool	  retained	 = cvarSystem->GetCVarBool( "ui_retained" );
	if ( retained && !setup.document ) {
		setup.document = uiManager->FindGui( "guis/hud/player_setup.rui", true, true );
	} else if ( !retained && setup.document ) {
		uiManager->DeAlloc( setup.document );
		setup.document = NULL;
		setup.layers   = 0;
	}
	int previous	   = Min( setup.layers, 64 );
	setup.layers	   = 0;
	idList<int>	   labels;
	idList<idVec4> colors;
	for ( int i = 0; i < count; ++i ) {
		const idStr item = setup.Key( i );
		if ( !setup.appearance.Paint( page.GetInt( item + "_appearance_slot" ), gameLocal.realClientTime, interval ) ||
			 !setup.Visible( menu, item ) ) {
			continue;
		}
		const idVec4 rect	   = setup.Rect( item );
		const bool	 highlight = i == focus || ( colorFocus && !item.Icmp( "effectentry" ) );
		const bool	 enabled   = setup.Enabled( menu, item );
		idVec4		 fore	   = !enabled	 ? page.GetVec4( "disablecolor", ".5 .5 .5 1" )
								 : highlight ? colorWhite
											 : page.GetVec4( item + "_forecolor", "1 1 1 1" );
		if ( !highlight && enabled && !setup.characterButton.IsEmpty( ) && setup.character.Tab( item ) >= 0 ) {
			const idStr key = setup.characterButton + "_ink_" + item;
			if ( page.FindKey( key ) ) {
				fore = page.GetVec4( key );
			}
		}
		const idVec4 back	   = page.GetVec4( item + "_backcolor", "0 0 0 0" );
		const idStr	 name	   = page.GetString( item + "_name" );
		if ( !name.Icmp( "headlist" ) ) {
			SetupHeadsPaintMP( setup, rect, menu, i == focus );
			continue;
		}
		if ( !name.Icmp( "effectfield" ) || !name.Icmp( "effectfield2" ) ) {
			if ( setup.document ) {
				labels.Append( i );
				colors.Append( fore );
			} else {
				SetupEffectMP( setup, menu, rect, fore );
			}
			continue;
		}
		if ( back.w > 0 ) {
			SetupPanelMP( setup, rect.x, rect.y, rect.z, rect.w, back );
		}
		const bool icon = !name.Icmp( "saber" ) || !name.Icmp( "configforcebutton" ) || !name.Icmp( "custom" );
		SetupPictureMP( setup, page.GetString( item + "_background" ), rect, icon ? fore : colorWhite );
		if ( page.GetInt( item + "_border" ) == 1 ) {
			SetupBorderMP( setup, rect, page.GetFloat( item + "_bordersize", "1" ),
						   page.GetVec4( item + "_bordercolor" ) );
		}
		if ( setup.character.profile && !name.Icmp( "character" ) ) {
			PaintSetupLayersMP( setup, menu, previous, labels, colors );
			jkx::menuItemTransition_t &motion = setup.characterRect;
			motion.PaintRect( page.GetBool( "campaign" ) ? Sys_Milliseconds( ) : gameLocal.realClientTime );
			const idVec4 rect( motion.value, motion.other, motion.width, motion.height );
			jkx::DrawCharacterPreviewJK3( page, rect, setup.character.family, setup.character.Skin( ),
										  setup.character.color / 255.f );
		}
		if ( setup.character.profile && setup.character.List( item ) >= 0 ) {
			CharacterListPaintJK3( setup, menu, item, setup.character.List( item ), i == focus );
			continue;
		}
		if ( !setup.document ) {
			SetupLabelMP( setup, menu, item, fore, enabled && i == setup.focus );
		} else if ( *page.GetString( item + "_text" ) || !item.Icmp( "speciesbut" ) ) {
			labels.Append( i );
			colors.Append( fore );
		}
	}
	PaintSetupLayersMP( setup, menu, previous, labels, colors );
	setup.layers = previous;
	if ( focus >= 0 ) {
		const char *desc = page.GetString( setup.Key( focus ) + "_desc" );
		if ( *desc ) {
			const float x	  = page.GetFloat( "descx" );
			const float y	  = page.GetFloat( "descy" );
			const float width = 2 * Min( x - 4, SCREEN_WIDTH - x - 4 );
			// Outcast puts help below the action row. Academy puts it in
			// the strip between the lower panel and the row's first label.
			const idVec4 box   = setup.Rect( "background_4" );
			const bool	 beforeButtons = menu.academy && !setup.character.profile;
			const float	 upper		   = beforeButtons ? box.y + box.w : y;
			const float	 lower = beforeButtons
									 ? setup.Rect( "applycurrent" ).y + page.GetFloat( "applycurrent_textaligny" ) - 1
									 : panel.y + panel.w;
			SetupTextMP( common->GetLocalizedString( desc ), x, y, width, page.GetVec4( "desccolor", "1 1 1 1" ),
						 menu.academy ? 4 : 2, page.GetFloat( "descscale", "1" ), page.GetInt( "descalignment", "1" ),
						 upper, lower, true );
		}
	}
	if ( menu.pointer ) {
		jkx::DrawMenuCursor( menu.academy, true, menu.mouseX, menu.mouseY );
	}
	renderSystem->SetColor( colorWhite );
}
