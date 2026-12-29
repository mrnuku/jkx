// Copyright (C) 2026 JKX

// Menu_Paint visits the model at its authored index. Flush the panel
// before that view, then collect foreground items such as charmenu_bottom.
static void PaintSetupLayersMP( const jkx::playerSetupMP_t &setup, int &previous, retainedLabels_t &labels ) {
	for ( int i = setup.layers; i < previous; ++i ) {
		setup.document->SetStateBool( va( "layer%d_visible", i ), false );
	}
	labels.Present( gameLocal.realClientTime );
	// The panel can flush twice around the character preview. Don't carry
	// the list in front of the second pass or into another appearance tab.
	for ( const char *role : { "heads2", "heads3", "head", "torso", "lower", "tint" } ) {
		setup.document->SetStateBool( va( "%s_visible", role ), false );
	}
	previous	 = Min( setup.layers, 64 );
	setup.layers = 0;
}

static void DrawPlayerSetupMP( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu ) {
	const idDict &page		 = *setup.page;
	const int	  focus		 = menu.pointer ? setup.hover : setup.focus;
	const bool	  colorFocus = !menu.academy && !setup.Key( focus ).Icmp( "effectfield" );
	const idVec4  panel		 = page.GetVec4( "rect" );
	const int	  count		 = page.GetInt( "count" );
	const int	  interval	 = page.GetInt( "appearanceincrement" );
	if ( !setup.document ) {
		setup.document = uiManager->FindGui( "guis/hud/player_setup.rui", true, true );
		if ( !setup.document )
			return;
	}
	int previous = Min( setup.layers, 64 );
	setup.layers = 0;
	retainedLabels_t labels( *setup.document );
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
		const idVec4 back = page.GetVec4( item + "_backcolor", "0 0 0 0" );
		const idStr	 name = page.GetString( item + "_name" );
		if ( !name.Icmp( "headlist" ) ) {
			SetupHeadsPaintMP( setup, rect, menu, i == focus );
			continue;
		}
		if ( !name.Icmp( "effectfield" ) || !name.Icmp( "effectfield2" ) ) {
			SetupEffectMP( setup, menu, rect, fore );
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
			PaintSetupLayersMP( setup, previous, labels );
			labels.Clear( );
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
		SetupLabelMP( setup, menu, item, fore, enabled && i == setup.focus, labels, i );
	}
	if ( focus >= 0 ) {
		const char *desc = page.GetString( setup.Key( focus ) + "_desc" );
		if ( *desc ) {
			const float x	  = page.GetFloat( "descx" );
			const float y	  = page.GetFloat( "descy" );
			const float width = 2 * Min( x - 4, SCREEN_WIDTH - x - 4 );
			// Outcast puts help below the action row. Academy puts it in
			// the strip between the lower panel and the row's first label.
			const idVec4 box		   = setup.Rect( "background_4" );
			const bool	 beforeButtons = menu.academy && !setup.character.profile;
			const float	 upper		   = beforeButtons ? box.y + box.w : y;
			const float	 lower = beforeButtons
									 ? setup.Rect( "applycurrent" ).y + page.GetFloat( "applycurrent_textaligny" ) - 1
									 : panel.y + panel.w;
			labels( "help", common->GetLocalizedString( desc ), x, y, width, page.GetVec4( "desccolor", "1 1 1 1" ),
					menu.academy ? 4 : 2, page.GetFloat( "descscale", "1" ), page.GetInt( "descalignment", "1" ), upper,
					lower, true );
		}
	}
	PaintSetupLayersMP( setup, previous, labels );
	setup.layers = previous;
	if ( menu.pointer ) {
		jkx::DrawMenuCursor( menu.academy, true, menu.mouseX, menu.mouseY );
	}
	renderSystem->SetColor( colorWhite );
}
