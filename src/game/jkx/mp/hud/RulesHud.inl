// Copyright (C) 2026 JKX
static void RulePanelMP( const jkx::controls_t &state, const char *key, const idVec4 &rect ) {
	state.document->SetStateFloat( va( "%sX", key ), rect.x );
	state.document->SetStateFloat( va( "%sY", key ), rect.y );
	state.document->SetStateFloat( va( "%sW", key ), rect.z );
	state.document->SetStateFloat( va( "%sH", key ), rect.w );
}

static void BindRulesMP( const jkx::controls_t &state ) {
	const jkx::rulesMP_t &rules = state.rules;
	state.document->SetStateFloat( "rulesPage", rules.page ? rules.section : -1 );
	if ( !rules.page ) {
		return;
	}
	const idDict &page	 = *rules.page;
	const idStr	  prefix = va( "page%d_", rules.section );
	const int	  count	 = rules.section == 5 ? 2 : page.GetInt( prefix + "count" );
	const idVec4  empty( 0, 0, 0, 0 );
	const idVec4  view =
		rules.section && rules.selected >= 0 ? page.GetVec4( va( "%sview", rules.ViewPrefix( ) ) ) : empty;
	idVec4 focus = empty;
	if ( rules.focus == count ) {
		focus.Set( 30, 441, 190, 30 );
	} else if ( rules.focus >= 0 && rules.focus < count ) {
		if ( rules.section != 5 ) {
			focus = page.GetVec4( prefix + va( "%d_rect", rules.focus ) );
			if ( state.academy && !rules.section ) {
				// setitemrect on button_glow uses a wider strip than the hit box.
				focus.Set( 175, focus.y + 6, 300, 30 );
			}
		} else if ( !rules.focus ) {
			// rules_moves.menu sets the glow independently of its type selector.
			focus.Set( 0, 73, 320, 24 );
		}
	}
	RulePanelMP( state, "ruleFocus", focus );
	RulePanelMP( state, "ruleView", view );
	state.document->SetStateFloat( "ruleThumb", view.y + rules.DrawThumb( state.y - int( view.y ) ) );
	state.document->SetStateBool( "ruleBack", rules.focus == count || rules.section == 0 || rules.section == 5 );
	for ( int i = 0; i < 2; ++i ) {
		const char		 *key	= i ? "ruleIcon2" : "ruleIcon";
		const idStr		  row	= prefix + va( "%d_", rules.selected );
		const char		 *name	= page.GetString( row + ( i ? "icon2" : "icon" ) );
		const idMaterial *image = *name ? declManager->FindMaterial( name, false ) : NULL;
		const bool valid = image && image->GetState( ) != DS_DEFAULTED && image->ImageName( ) && *image->ImageName( );
		state.document->SetStateString( key, valid ? image->ImageName( ) : "" );
		RulePanelMP( state, key, valid ? page.GetVec4( row + ( i ? "iconrect2" : "iconrect" ) ) : empty );
	}
}

static void RulesLabelMP( const idDict &page, const idStr &item, bool selected, bool focused, int time,
						  controlLabels_t &labels, const idStr &role, const char *token = NULL ) {
	const idVec4 rect  = page.GetVec4( item + "_rect" );
	const char	*label = token ? token : page.GetString( item + "_text" );
	if ( !*label || rect.z <= 0 ) {
		return;
	}
	const float	 x	   = rect.x + page.GetFloat( item + "_textalignx" );
	const float	 y	   = rect.y + page.GetFloat( item + "_textaligny" );
	const int	 align = page.GetInt( item + "_textalign" );
	const idVec4 color = focused	? colorWhite * jkx::MenuFocusPulse( time )
						 : selected ? colorWhite
									: page.GetVec4( item + "_forecolor", "1 1 1 1" );
	labels( role, common->GetLocalizedString( label ), x, y, rect.z, color, page.GetInt( item + "_font", "2" ),
			page.GetFloat( item + "_textscale", "1" ), align, Min( rect.y, y ), rect.y + rect.w, false );
}

static void DrawRulesMP( const jkx::controls_t &state, int time, controlLabels_t &labels ) {
	const jkx::rulesMP_t &rules = state.rules;
	if ( !rules.page ) {
		return;
	}
	const idDict &page	 = *rules.page;
	const idStr	  prefix = va( "page%d_", rules.section );
	const bool	  moves	 = rules.section == 5;
	const int	  count	 = moves ? 2 : page.GetInt( prefix + "count" );
	RulesLabelMP( page, prefix + "header", false, false, time, labels, "ruleHeader" );
	RulesLabelMP( page, prefix + "back", false, rules.focus == count, time, labels, "ruleBackLabel" );
	if ( moves ) {
		RulesLabelMP( page, "page5_titles", false, false, time, labels, "ruleTitles" );
		RulesLabelMP( page, "page5_moves", false, false, time, labels, "ruleMoves" );
		RulesLabelMP( page, "page5_type", false, rules.focus == 0, time, labels, "ruleType",
					  page.GetString( va( "page5_%d_text", rules.selected ) ) );
		const int	 entries = page.GetInt( va( "page5_%d_count", rules.selected ) );
		const idVec4 list	 = page.GetVec4( "page5_list_rect" );
		for ( int i = 0; i < entries; ++i ) {
			const char	*item  = page.GetString( va( "page5_%d_%d_text", rules.selected, i ) );
			const float	 y	   = list.y + 1 + 16 * i;
			const idVec4 color = rules.move == i ? colorWhite : page.GetVec4( "page5_list_forecolor" );
			labels( va( "ruleItem%d", i ), common->GetLocalizedString( item ), list.x + 3, y, list.z - 22, color, 2,
					.7f, 0, y, y + 16, false );
		}
	} else {
		for ( int i = 0; i < count; ++i ) {
			RulesLabelMP( page, prefix + va( "%d", i ), i == rules.selected, i == rules.focus, time, labels,
						  va( "ruleItem%d", i ) );
		}
	}

	if ( rules.count && rules.lineHeight > 0 ) {
		const idStr	 pane  = rules.ViewPrefix( );
		const idVec4 view  = page.GetVec4( pane + "view" );
		const float	 top   = view.y + 1 + page.GetFloat( pane + "viewy" );
		const char	*text  = common->GetLocalizedString( page.GetString( va( "%sdesc", rules.DescriptionPrefix( ) ) ) );
		const idVec4 color = state.academy ? idVec4( .549f, .854f, 1, 1 ) : idVec4( .433f, .703f, .722f, 1 );
		// Item_TextScroll_Paint reserves the two frame pixels, while
		// PageUp and PageDown use the full extent for their increment.
		const int visible = ( rules.height - 2 ) / rules.lineHeight;
		for ( int i = 0; i < visible && i + rules.first < rules.count; ++i ) {
			const jkx::scrollLineMP_t &line = rules.lines[ rules.first + i ];
			const float				   y	= top + i * rules.lineHeight;
			labels( va( "ruleLine%d", i ), idStr( text, line.start, line.end ), view.x + 5, y, view.z - 26, color,
					state.academy ? 4 : 2, state.academy ? 1.f : .7f, 0, y, y + rules.lineHeight, false );
		}
	}
	if ( rules.focus >= 0 && rules.focus <= count ) {
		const char *key	 = rules.focus == count ? "back"
						   : moves				? ( rules.focus ? "list" : "type" )
												: va( "%d", rules.focus );
		const char *hint = page.GetString( prefix + key + "_hint" );
		if ( *hint ) {
			const float	 x	   = state.academy ? 320 : 375;
			const float	 y	   = state.academy ? 424 : 425;
			const idVec4 color = state.academy ? idVec4( 1, .682f, 0, .8f ) : idVec4( .235f, .882f, .847f, 1 );
			labels( "ruleHint", common->GetLocalizedString( hint ), x, y, ( 636 - x ) * 2, color, state.academy ? 4 : 2,
					state.academy ? 1.f : .8f, 1, y, 444, true );
		}
	}
}
