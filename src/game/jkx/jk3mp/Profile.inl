// Copyright (C) 2026 JKX
// Academy player.menu, player2.menu and saber.menu, before a local player exists.
namespace jkx {
namespace {
saberMenu_t profileSabers;

void PublishHilts( idUserInterface &gui ) {
	gui.SetStateInt( "jk.stage", 2 );
	gui.SetStateInt( "jk.category", profileSabers.Category( ) );
	gui.SetStateString( "jk.hiltModel", profileSabers.Value( 1 ) );
	for ( int row = 1; row <= 2; row++ ) {
		const saberListMP_t list = profileSabers.List( row );
		gui.SetStateInt( va( "jk.selected%d", row ), list.selected );
		for ( int i = 0; i < 10; ++i ) {
			const char *name  = i < list.count ? profileSabers.Hilt( row, i - list.selected ) : nullptr;
			const idStr label = name ? HiltLabel( name ) : "";
			gui.SetStateString( va( "jk.hilt%d_%d", row, i ), label );
		}
	}
}

void ProfileHeads( idUserInterface &gui, const idDict &page, const idStr &action, int pick ) {
	const idDict &state	 = gui.State( );
	idStr		  model	 = cvarSystem->GetCVarString( "model" );
	const bool	  custom = model.Find( '|' ) >= 0;
	int			  skin	 = model.Find( "/red", false ) >= 0 ? 1 : model.Find( "/blue", false ) >= 0 ? 2 : 0;
	if ( model.Find( '/' ) >= 0 ) {
		model.StripFilename( );
	}
	const bool cycle = action == "skin";
	if ( cycle ) {
		skin = ( state.GetInt( "jk.teamSkin" ) + ( pick < 0 ? 2 : 1 ) ) % 3;
	}
	const char *filter = skin == 1 ? "/red" : skin == 2 ? "/blue" : "/default";
	idList<int> heads;
	int			family = -1;
	for ( int i = 0; i < page.GetInt( "headcount" ); ++i ) {
		idStr head = page.GetString( va( "head%d", i ) );
		if ( head.Find( filter, false ) < 0 ) {
			continue;
		}
		head.StripFilename( );
		if ( !head.Icmp( model ) ) {
			family = heads.Num( );
		}
		heads.Append( i );
	}
	// UI_SelectedTeamHead works in filtered indices. A custom composite
	// has no selected cell until the user actually chooses a portrait.
	int		  selected = SetupPortraitMP( heads.Num( ), family, cvarSystem->GetCVarInteger( "ui_selectedModelIndex" ),
										  custom && !cycle );
	const int last	   = Max( 0, ( heads.Num( ) + 5 ) / 6 - 3 );
	int		  first	   = state.GetInt( "jk.row" );
	if ( action == "roster" || cycle ) {
		first = Max( 0, selected / 6 - 2 );
	} else if ( action == "scrollHeads" ) {
		first += pick < 0 ? -1 : 1;
	}
	first = idMath::ClampInt( 0, last, first );
	if ( action == "head" && pick >= 0 && pick < 18 && first * 6 + pick < heads.Num( ) ) {
		selected = first * 6 + pick;
	} else if ( action == "head" ) {
		return;
	}
	if ( selected >= 0 && ( cycle || action == "head" ) ) {
		cvarSystem->SetCVarString( "model", page.GetString( va( "head%d", heads[ selected ] ) ) );
		cvarSystem->SetCVarInteger( "ui_selectedModelIndex", selected );
	}
	gui.SetStateInt( "jk.teamSkin", skin );
	gui.SetStateInt( "jk.row", first );
	gui.SetStateInt( "jk.rowMax", last );
	gui.SetStateFloat( "jk.thumbY", 361.5f + ( last ? 216.0f * first / last : 0.0f ) );
	gui.SetStateInt( "jk.headMark", selected - first * 6 );
	gui.SetStateString( "jk.teamText", common->GetLocalizedString( page.GetString( va( "skin%d", skin ) ) ) );
	for ( int i = 0; i < 18; i++ ) {
		const int index = first * 6 + i;
		idStr	  icon;
		if ( index < heads.Num( ) ) {
			icon = "q4-decl/";
			icon += page.GetString( va( "head%d_icon", heads[ index ] ) );
		}
		gui.SetStateString( va( "jk.head%d", i ), icon );
	}
	gui.SetStateInt( "jk.stage", 0 );
	gui.SetStateInt( "play.page", 7 );
}

bool ProfileParts( idUserInterface &gui, const idDict &page, const idStr &action, int pick ) {
	const idDict &state	  = gui.State( );
	const bool	  opening = action == "custom";
	const bool	  cycle	  = action == "species";
	const int	  count	  = page.GetInt( "speciescount" );
	int			  species = state.GetInt( "jk.family" );
	if ( count <= 0 ) {
		return false;
	}
	idStr request;
	if ( opening ) {
		request = cvarSystem->GetCVarString( "model" );
		if ( request.Find( '|' ) < 0 ) {
			request =
				va( "%s/%s|%s|%s", cvarSystem->GetCVarString( "ui_char_model" ),
					cvarSystem->GetCVarString( "ui_char_skin_head" ), cvarSystem->GetCVarString( "ui_char_skin_torso" ),
					cvarSystem->GetCVarString( "ui_char_skin_legs" ) );
		}
		idStr family = request;
		family.StripFilename( );
		species = 0;
		for ( int i = 0; i < count; ++i ) {
			if ( !family.Icmp( page.GetString( va( "species%d", i ) ) ) ) {
				species = i;
				break;
			}
		}
	} else if ( cycle && species >= 0 && species < count ) {
		species = ( species + ( pick < 0 ? count - 1 : 1 ) ) % count;
	}
	characterMenuJK3MP_t draft;
	int					 first;
	if ( species < 0 || species >= count || !draft.SelectSpecies( page, species, request ) ||
		 !EditCreationJK3( state, draft, opening, cycle, first ) ) {
		return false;
	}
	// Keep ui_char_* across Back. Only UpdateCharModel publishes the
	// composed identity and tint to the arena userinfo.
	cvarSystem->SetCVarString( "ui_char_model", draft.family );
	const char *const parts[]	 = { "ui_char_skin_head", "ui_char_skin_torso", "ui_char_skin_legs" };
	const char *const channels[] = { "char_color_red", "char_color_green", "char_color_blue" };
	for ( int i = 0; i < 3; ++i ) {
		cvarSystem->SetCVarString( parts[ i ], draft.Choice( i, draft.selected[ i ] ) );
		cvarSystem->SetCVarInteger( va( "ui_%s", channels[ i ] ), int( draft.color[ i ] ) );
	}
	if ( action == "next" ) {
		const idStr model = draft.family + "/" + draft.Parts( "|" );
		if ( model.Length( ) >= 64 ) {
			return false;
		}
		cvarSystem->SetCVarString( "model", model );
		cvarSystem->SetCVarInteger( "ui_selectedModelIndex", -1 );
		for ( int i = 0; i < 3; ++i ) {
			cvarSystem->SetCVarInteger( channels[ i ], int( draft.color[ i ] ) );
		}
	} else {
		PublishCreation( gui, page, draft, first );
		gui.SetStateInt( "jk.stage", 1 );
	}
	return true;
}
}

void ArenaProfileJK3MP( idUserInterface &gui ) {
	const idDict &state	 = gui.State( );
	const idStr	  action = state.GetString( "jk.action" );
	const int	  pick	 = state.GetInt( "jk.option" );
	const int	  stage	 = state.GetInt( "jk.stage" );
	if ( action == "roster" || ( !stage && ( action == "skin" || action == "head" || action == "scrollHeads" ) ) ) {
		const idDict *page = gameLocal.FindEntityDefDict( "jk3/hud/player_setup", false );
		if ( page && page->GetInt( "headcount" ) > 0 ) {
			ProfileHeads( gui, *page, action, pick );
		}
		return;
	}
	if ( stage == 2 ) {
		if ( action == "begin" || action == "escape" || action == "leave" ) {
			if ( !profileSabers.Apply( ) ) {
				return;
			}
			gui.SetStateInt( "jk.stage", 0 );
			gui.SetStateInt( "play.page", -1 );
			jkxSaberPreview::Clear( );
			return;
		}
		const int row = action == "type"	? 0
						: action == "right" ? 1
						: action == "left"	? 2
						: action == "blade" ? 3
						: action == "other" ? 4
											: -1;
		if ( profileSabers.Select( row, pick, false ) ) {
			PublishHilts( gui );
		}
		return;
	}
	if ( stage == 1 || action == "custom" ) {
		const idDict *page = gameLocal.FindEntityDefDict( "jk3/hud/player_custom", false );
		if ( !page || !ProfileParts( gui, *page, action, pick ) ) {
			return;
		}
	}
	if ( action == "next" ) {
		profileSabers.Open( );
		profileSabers.motion = saberTransition_t( false );
		PublishHilts( gui );
	}
}

bool ArenaPreviewJK3MP( int time ) {
	return jkxSaberPreview::RenderLoadout( idVec4( 12, 120, 615, 295 ), profileSabers.Category( ),
										   profileSabers.Value( 1 ), profileSabers.Value( 2 ), profileSabers.Value( 3 ),
										   profileSabers.Value( 4 ), PreviewYawJK3( 180, time, 20 ),
										   profileSabers.motion.PrimaryY( time ), 0, true );
}
} // namespace jkx
