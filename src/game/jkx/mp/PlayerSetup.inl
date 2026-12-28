// Copyright (C) 2026 JKX
// Included beside the Force and saber editor commands.
#include "SetupLayout.h"

static idCVar ui_selectedModelIndex( "ui_selectedModelIndex", "16", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
									 "Selected row of the arena portrait feeder" );

static void SetSetupFirstMP( int first ) {
	if ( first != playerSetup.first ) {
		playerSetup.first = first;
		gameLocal.DPrintf( "Player setup %s first=%d selected=%d\n", forceMenu.academy ? "jk3" : "jk2", first,
						   playerSetup.selected );
	}
}

static const char *SetupModelCvarMP( ) {
	return !forceMenu.academy && forceMenu.teams ? "team_model" : "model";
}

static void SetupHeadsMP( bool initial );

static void UpdateSetupSkinMP( bool opening ) {
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || !playerSetup.page || playerSetup.character.profile || ( !opening && !forceMenu.teams ) ) {
		return;
	}
	const int team = player->spectating ? 3 : player->team == TEAM_MARINE ? 1 : 2;
	int		  held = playerSetup.skin;
	if ( opening && forceMenu.academy ) {
		const char *model = cvarSystem->GetCVarString( SetupModelCvarMP( ) );
		held			  = strstr( model, "/red" ) ? 1 : strstr( model, "/blue" ) ? 2 : 0;
	}
	const int skin = jkx::SetupSkinMP( forceMenu, team, held );
	if ( opening || skin != playerSetup.skin ) {
		// Rebuild the feeder on an authoritative team change without
		// committing another model or continuing the previous drag.
		playerSetup.dragging = false;
		playerSetup.skin	 = skin;
		SetupHeadsMP( true );
	}
}

const jkx::playerSetupMP_t *jkx::CurrentPlayerSetupMP( ) {
	UpdateSetupSkinMP( false );
	// An authoritative team change can hide the focused join/apply item.
	// Leave it without activating its replacement on a pending Enter.
	if ( playerSetup.page && playerSetup.focus >= 0 &&
		 !playerSetup.Active( forceMenu, playerSetup.Key( playerSetup.focus ) ) ) {
		playerSetup.focus = -1;
		playerSetup.hover = -1;
	}
	if ( playerSetup.page && playerSetup.dragging && playerSetup.repeat.step &&
		 playerSetup.repeat.Repeat( gameLocal.realClientTime ) ) {
		const int capture = playerSetup.character.capture;
		if ( capture >= 0 ) {
			const setupScrollMP_t scroll		   = playerSetup.CharacterScroll( capture );
			playerSetup.character.first[ capture ] = scroll.Clamp( scroll.first + playerSetup.repeat.step );
		} else {
			const setupScrollMP_t scroll = playerSetup.Scroll( false, playerSetup.Rect( "headlist" ) );
			SetSetupFirstMP( scroll.Clamp( scroll.first + playerSetup.repeat.step ) );
		}
	}
	return playerSetup.page ? &playerSetup : NULL;
}

static int SetupGameTypeMP( const jkx::forceMenu_t &menu ) {
	if ( jkx::HolocronMP( ) ) {
		return 1;
	}
	if ( jkx::JediMasterMP( ) ) {
		return 2;
	}
	if ( menu.teams ) {
		return menu.academy ? 6 : 5;
	}
	return rvDuelGameState::PowerDuel( ) ? 4 : gameLocal.gameType == GAME_DUEL ? 3 : 0;
}

bool jkx::playerSetupMP_t::Visible( const forceMenu_t &menu, const idStr &item ) const {
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || item.IsEmpty( ) ) {
		return false;
	}
	if ( character.profile ) {
		if ( page->GetBool( "campaign" ) ) {
			// This is an in-game editor. Main-menu navigation belongs to the front end.
			if ( item.Find( "newgamebutton", false ) == 0 || item.Find( "loadgamebutton", false ) == 0 ||
				 item.Find( "controlsbutton", false ) == 0 || item.Find( "setupbutton", false ) == 0 ||
				 item.Find( "exitgamebutton", false ) == 0 ) {
				return false;
			}
			if ( !item.Icmp( "backbutton" ) ) {
				return true;
			}
		}
		return menu.academy &&
			   character.Visible( item, Key( menu.pointer ? hover : focus ), page->GetBool( item + "_visible" ) );
	}
	if ( !SetupGateMP( *page->GetString( item + "_cvartest" ) != 0, SetupGameTypeMP( menu ),
					   page->GetInt( item + "_showcvar" ), page->GetInt( item + "_hidecvar" ) ) ) {
		return false;
	}
	const char *name  = page->GetString( item + "_name" );
	const char *group = page->GetString( item + "_group" );
	if ( MenuMatches( name, group, "highlights" ) || MenuMatches( name, group, "nameglow" ) ) {
		// Menu_SetNext/PrevCursorItem also runs mouseEnter on the newly
		// focused item. The real pointer retains its independent position.
		const idStr over = page->GetString( Key( menu.pointer ? hover : focus ) + "_name" );
		if ( !over.Icmp( "namefield" ) ) {
			return MenuMatches( name, group, "nameglow" );
		}
		if ( !over.Icmp( "applycurrent" ) ) {
			return MenuMatches( name, group, "applyjoinButton" );
		}
		if ( !over.Icmp( "configforcebutton" ) ) {
			return MenuMatches( name, group, "configforcebuttonback" );
		}
		return MenuMatches( name, group, over + "Button" );
	}
	return SetupGroupMP( menu, player->spectating, name, group, page->GetBool( item + "_visible" ) );
}

bool jkx::playerSetupMP_t::Enabled( const forceMenu_t &menu, const idStr &item ) const {
	return SetupGateMP( *page->GetString( item + "_cvartest" ) != 0, SetupGameTypeMP( menu ),
						page->GetInt( item + "_enablecvar" ), page->GetInt( item + "_disablecvar" ) );
}

bool jkx::playerSetupMP_t::Active( const forceMenu_t &menu, const idStr &item ) const {
	if ( character.profile ) {
		return ( character.List( item ) >= 0 || character.Tab( item ) >= 0 || !item.Icmp( "speciesbut" ) ||
				 !item.Icmp( "backmenu_button" ) || !item.Icmp( "applycurrent" ) ||
				 ( page->GetBool( "campaign" ) && ( !item.Icmp( "next" ) || !item.Icmp( "backbutton" ) ) ) ) &&
			   Visible( menu, item ) && Enabled( menu, item );
	}
	const setupActionMP_t action = Action( item );
	if ( action == setupActionMP_t::NONE || ( action == setupActionMP_t::HEAD && !heads.Num( ) ) ||
		 page->GetBool( item + "_decoration" ) || !Visible( menu, item ) || !Enabled( menu, item ) ) {
		return false;
	}
	return SetupActionMP( action, menu, gameLocal.GetLocalPlayer( )->spectating,
						  jkx::HolocronMP( ) || jkx::JediMasterMP( ) );
}

static void SetupHeadsMP( bool initial ) {
	// UI_SelectedTeamHead counts only the currently selected skin set.
	const char *filter = playerSetup.skin == 1 ? "/red" : playerSetup.skin == 2 ? "/blue" : "/default";
	idStr		model  = cvarSystem->GetCVarString( SetupModelCvarMP( ) );
	const bool	custom = forceMenu.academy && model.Find( '|' ) >= 0;
	int			family = -1;
	if ( model.Find( '/' ) >= 0 ) {
		model.StripFilename( );
	}
	playerSetup.heads.Clear( );
	const int count = playerSetup.page->GetInt( "headcount" );
	for ( int i = 0; i < count; ++i ) {
		idStr head = playerSetup.page->GetString( va( "head%d", i ) );
		if ( head.Find( filter, false ) < 0 ) {
			continue;
		}
		head.StripFilename( );
		if ( initial && !head.Icmp( model ) ) {
			family = playerSetup.heads.Num( );
		}
		playerSetup.heads.Append( i );
	}
	const int saved		   = initial ? ui_selectedModelIndex.GetInteger( ) : playerSetup.selected;
	playerSetup.selected   = jkx::SetupPortraitMP( playerSetup.heads.Num( ), family, saved, initial && custom );
	playerSetup.headCursor = Max( 0, playerSetup.selected );
	const jkx::setupScrollMP_t scroll = playerSetup.Scroll( forceMenu.academy, playerSetup.Rect( "headlist" ) );
	SetSetupFirstMP( scroll.Reveal( playerSetup.headCursor ) );
}

static void ChangeSetupFocusMP( int row ) {
	if ( row == playerSetup.focus ) {
		return;
	}
	if ( playerSetup.focus >= 0 ) {
		RunSetupModelScriptMP( *playerSetup.page, playerSetup.Key( playerSetup.focus ) + "_leavefocus" );
	}
	playerSetup.focus = row;
	if ( row >= 0 ) {
		RunSetupModelScriptMP( *playerSetup.page, playerSetup.Key( row ) + "_onfocus" );
	}
}

static void StepSetupMP( int step, bool sound ) {
	const int count = playerSetup.page->GetInt( "count" );
	int		  row	= playerSetup.focus < 0 && step < 0 ? 0 : playerSetup.focus;
	for ( int i = 0; i < count; ++i ) {
		row = ( row + step + count ) % count;
		if ( playerSetup.Active( forceMenu, playerSetup.Key( row ) ) ) {
			ChangeSetupFocusMP( row );
			if ( sound ) {
				ArenaMenuSoundMP( "menuroam" );
			}
			return;
		}
	}
	ChangeSetupFocusMP( -1 );
}

static bool SetupContainsMP( const idVec4 &r ) {
	return jkx::MenuRect( forceMenu.mouseX, forceMenu.mouseY, r.x, r.y, r.z, r.w );
}

static void FocusSetupPointerMP( ) {
	playerSetup.hover = -1;
	for ( int i = 0; i < playerSetup.page->GetInt( "count" ); ++i ) {
		const idStr key = playerSetup.Key( i );
		if ( SetupContainsMP( playerSetup.Rect( key ) ) && playerSetup.Active( forceMenu, key ) ) {
			playerSetup.hover = i;
			// Item_ListBox_MouseEnter moves the feeder cursor. Only a
			// selection commits the portrait and changes userinfo.
			if ( !playerSetup.character.profile && !key.Icmp( "headlist" ) ) {
				const idVec4 rect = playerSetup.Rect( key );
				const int	 hit  = jkx::SetupHeadHitMP( forceMenu.academy, int( forceMenu.mouseX - rect.x ),
														 int( forceMenu.mouseY - rect.y ), playerSetup.first,
														 playerSetup.heads.Num( ) );
				if ( hit >= 0 ) {
					playerSetup.headCursor = hit;
				}
			}
			if ( playerSetup.focus != i ) {
				ChangeSetupFocusMP( i );
				ArenaMenuSoundMP( "menuroam" );
			}
			return;
		}
	}
}

static bool OpenPlayerSetupMP( ) {
	const idDict *page =
		gameLocal.FindEntityDefDict( forceMenu.academy ? "jk3/hud/player_setup" : "jk2/hud/player_setup", false );
	if ( !page || page->GetInt( "count" ) <= 0 ) {
		return false;
	}
	ClosePlayerSetupMP( false );
	playerSetup.page	   = page;
	RunSetupModelScriptMP( *page, "onopen" );
	UpdateSetupSkinMP( true );
	playerSetup.name.Begin( cvarSystem->GetCVarString( "ui_name" ), page->GetInt( "namefield_maxchars" ),
							page->GetInt( "namefield_maxpaintchars" ) );
	// Menus_CloseByName drops window focus, not the item's focus.
	// Menus_ActivateByName then tests the cursor without a second click.
	if ( setupReturnFocusMP >= 0 && setupReturnFocusMP < page->GetInt( "count" ) &&
		 playerSetup.Active( forceMenu, playerSetup.Key( setupReturnFocusMP ) ) ) {
		ChangeSetupFocusMP( setupReturnFocusMP );
	} else {
		StepSetupMP( 1, false );
	}
	if ( forceMenu.pointer ) {
		FocusSetupPointerMP( );
	}
	int controls = 0;
	for ( int row = 0; row < page->GetInt( "count" ); ++row ) {
		if ( playerSetup.Active( forceMenu, playerSetup.Key( row ) ) ) {
			++controls;
		}
	}
	gameLocal.DPrintf( "Player setup %s open controls=%d focus=%s\n", forceMenu.academy ? "jk3" : "jk2", controls,
					   playerSetup.Key( playerSetup.focus ).c_str( ) );
	return true;
}

static void SelectSetupHeadMP( ) {
	const char *model = playerSetup.Head( playerSetup.selected, false );
	if ( !*model ) {
		return;
	}
	ui_selectedModelIndex.SetInteger( playerSetup.selected );
	cvarSystem->SetCVarString( "model", model );
	if ( !forceMenu.academy ) {
		// Outcast's team skin system keeps both requests synchronized.
		cvarSystem->SetCVarString( "team_model", model );
	} else {
		// OpenJK restores standard colors on leaving the character builder.
		cvarSystem->SetCVarInteger( "char_color_red", 255 );
		cvarSystem->SetCVarInteger( "char_color_green", 255 );
		cvarSystem->SetCVarInteger( "char_color_blue", 255 );
	}
	gameLocal.DPrintf( "Player setup %s head=%d model=%s\n", forceMenu.academy ? "jk3" : "jk2", playerSetup.selected,
					   model );
}

static bool SetupScrollClickMP( const jkx::setupScrollMP_t &scroll, int position, bool secondary ) {
	const int step = scroll.Step( position );
	if ( step ) {
		SetSetupFirstMP( scroll.Clamp( scroll.first + step ) );
		if ( !secondary && ( step == 1 || step == -1 ) ) {
			const int now		 = gameLocal.realClientTime;
			playerSetup.dragging = true;
			playerSetup.repeat.Begin( step, 0, now );
		}
		return true;
	}
	if ( !secondary && position > scroll.Thumb( ) && position < scroll.Thumb( ) + 16 ) {
		playerSetup.dragging = true;
		playerSetup.repeat	 = { };
		return true;
	}
	return false;
}

// Home and End browse without invoking feederSelection. Only the focused
// list consumes these keys, after the name field has handled its cursor.
static int SetupListEdgeMP( const char *action, const jkx::setupScrollMP_t &scroll ) {
	return !idStr::Icmp( action, "home" ) ? 0 : !idStr::Icmp( action, "end" ) ? scroll.Limit( ) : -1;
}

static int SetupListPageMP( const char *action ) {
	return !idStr::Icmp( action, "pgup" ) ? -1 : !idStr::Icmp( action, "pgdn" ) ? 1 : 0;
}

static bool SetupHeadInputMP( int step, bool wheel, bool secondary, bool vertical, bool page = false ) {
	const bool				   academy = forceMenu.academy;
	const idVec4			   rect	   = playerSetup.Rect( "headlist" );
	const jkx::setupScrollMP_t scroll  = playerSetup.Scroll( academy, rect );
	if ( wheel ) {
		// FEEDER_Q3HEADS moves a whole row on Academy. Browsing the list
		// must not change userinfo until the user actually chooses a portrait.
		SetSetupFirstMP( scroll.Clamp( scroll.first + step * ( academy ? 6 : 1 ) ) );
		return playerSetup.first != scroll.first;
	}
	if ( forceMenu.pointer ) {
		const int x = int( forceMenu.mouseX - rect.x );
		const int y = int( forceMenu.mouseY - rect.y );
		if ( academy ? x > rect.z - 16 : y > rect.w - 16 ) {
			return SetupScrollClickMP( scroll, academy ? y : x, secondary );
		}
		const int hit = jkx::SetupHeadHitMP( academy, x, y, scroll.first, scroll.count );
		if ( hit < 0 ) {
			return false;
		}
		playerSetup.selected = hit;
	} else {
		const int next = scroll.Navigate( playerSetup.headCursor, step, vertical, page );
		if ( next < 0 ) {
			return false;
		}
		playerSetup.selected = next;
		SetSetupFirstMP( page ? scroll.PageFirst( next ) : scroll.Reveal( next ) );
	}
	playerSetup.headCursor = playerSetup.selected;
	SelectSetupHeadMP( );
	return true;
}

// Raven Item_TextField_HandleKey keeps the cursor in the edited item.
// ui_Name is a draft there, while Q4 ui_name is already networked.
static bool EditSetupNameMP( const char *action, int key, bool move ) {
	jkx::nameFieldMP_t &name = playerSetup.page ? playerSetup.name : forceMenu.filename;
	if ( !idStr::Icmp( action, "paste" ) ) {
		name.Paste( forceMenu.academy, key );
		return true;
	}
	if ( !name.editing ) {
		return !idStr::Icmp( action, "char" );
	}
	if ( move || !idStr::Icmp( action, "pgup" ) || !idStr::Icmp( action, "pgdn" ) ) {
		return true;
	}
	if ( !idStr::Icmp( action, "char" ) ) {
		name.Type( key );
	} else if ( !idStr::Icmp( action, "left" ) ) {
		name.MoveCursor( name.cursor - 1 );
	} else if ( !idStr::Icmp( action, "right" ) ) {
		name.MoveCursor( name.cursor + 1 );
	} else if ( !idStr::Icmp( action, "home" ) ) {
		name.MoveCursor( 0 );
	} else if ( !idStr::Icmp( action, "end" ) ) {
		name.MoveCursor( name.Length( ) );
	} else if ( !idStr::Icmp( action, "delete" ) ) {
		name.Remove( false );
	} else if ( !idStr::Icmp( action, "insert" ) ) {
		name.overstrike = !name.overstrike;
	} else {
		const bool done	   = !idStr::Icmp( action, "escape" ) || !idStr::Icmp( action, "enter" );
		const bool outside = !idStr::Icmp( action, "click" ) &&
							 ( playerSetup.page ? !SetupContainsMP( playerSetup.Rect( "namefield" ) )
												: forceMenu.Hit( ForceMenuUnitMP( ) ) != jkx::forceMenu_t::Filename );
		ui_playerNameEdit.SetInteger( 0 );
		return name.FinishEdit( forceMenu.academy, done, outside );
	}
	return true;
}

#include "../jk3mp/CharacterMenu.inl"

static void PlayerSetupInputMP( const char *action, bool move, bool secondary ) {
	using control	   = jkx::setupActionMP_t;
	const idDict &page = *playerSetup.page;
	if ( !idStr::Icmp( action, "cancel" ) || !*action ) {
		jkx::CloseForceMenuMP( );
		return;
	}
	if ( playerSetup.character.profile ) {
		CharacterInputJK3MP( action, move, secondary );
		return;
	}
	if ( !idStr::Icmp( action, "escape" ) ||
		 ( forceMenu.pointer && !move && !SetupContainsMP( page.GetVec4( "rect" ) ) ) ) {
		ClosePlayerSetupMP( true );
		jkx::CloseForceMenuMP( );
		return;
	}
	if ( !idStr::Icmp( action, "commit" ) ) {
		ApplyForceMenuMP( true );
		return;
	}
	UpdateSetupSkinMP( false );
	if ( playerSetup.dragging && move ) {
		if ( !playerSetup.repeat.step ) {
			const idVec4			   rect	  = playerSetup.Rect( "headlist" );
			const jkx::setupScrollMP_t scroll = playerSetup.Scroll( forceMenu.academy, rect );
			const int				   position =
				forceMenu.academy ? int( forceMenu.mouseY - rect.y ) : int( forceMenu.mouseX - rect.x );
			SetSetupFirstMP( scroll.Drag( position ) );
		}
		return;
	}
	playerSetup.dragging = false;
	playerSetup.hover	 = -1;
	if ( forceMenu.pointer ) {
		FocusSetupPointerMP( );
		if ( move || playerSetup.hover < 0 ) {
			return;
		}
	}
	const bool	  wheel = !idStr::Icmp( action, "wheelup" ) || !idStr::Icmp( action, "wheeldown" );
	const int	  step	= secondary || !idStr::Icmp( action, "left" ) || !idStr::Icmp( action, "wheelup" ) ? -1 : 1;
	const idStr	  item	= playerSetup.Key( playerSetup.focus );
	const control key	= playerSetup.Action( item );
	if ( key == control::HEAD && playerSetup.Active( forceMenu, item ) ) {
		// Enter executes the authored button cue without advancing the feeder.
		if ( !idStr::Icmp( action, "enter" ) ) {
			RunSetupModelScriptMP( page, item + "_action" );
			ArenaMenuSoundMP( "button1" );
			return;
		}
		const int edge =
			SetupListEdgeMP( action, playerSetup.Scroll( forceMenu.academy, playerSetup.Rect( "headlist" ) ) );
		if ( edge >= 0 ) {
			SetSetupFirstMP( edge );
			ArenaMenuSoundMP( "button1" );
			return;
		}
		const int  jump		 = SetupListPageMP( action );
		const bool up		 = !idStr::Icmp( action, "up" );
		const bool vertical	 = forceMenu.academy && ( up || !idStr::Icmp( action, "down" ) );
		const int  direction = jump ? jump : up ? -1 : 1;
		if ( ( jump || vertical ) && SetupHeadInputMP( direction, false, false, vertical, jump != 0 ) ) {
			ArenaMenuSoundMP( "button1" );
			return;
		}
	}
	if ( !idStr::Icmp( action, "up" ) || !idStr::Icmp( action, "down" ) || !idStr::Icmp( action, "tab" ) ||
		 ( wheel && key != control::HEAD ) ) {
		StepSetupMP( !idStr::Icmp( action, "up" ) ? -1 : step, true );
		return;
	}
	const bool accept = forceMenu.pointer || !idStr::Icmp( action, "enter" );
	if ( !playerSetup.Active( forceMenu, item ) || !jkx::SetupActivateMP( key, accept ) ||
		 ( !accept && !wheel && idStr::Icmp( action, "left" ) && idStr::Icmp( action, "right" ) ) ) {
		return;
	}
	if ( accept ) {
		RunSetupModelScriptMP( page, item + "_action" );
	}
	if ( key == control::MODEL ) {
		SetupHeadsMP( true );
		return;
	}
	if ( key == control::CUSTOM ) {
		OpenCharacterJK3( NULL );
		return;
	}
	if ( key == control::NAME ) {
		// Academy runs namefield's action on either mouse button, not Enter.
		if ( forceMenu.academy && forceMenu.pointer ) {
			ArenaMenuSoundMP( "button1" );
		}
		playerSetup.name.StartEdit( forceMenu.academy );
		ui_playerNameEdit.SetInteger( forceMenu.academy ? 2 : 1 );
		return;
	}
	const jkx::teamRequestMP_t request = jkx::SetupTeamMP( key );
	if ( key == control::APPLY || request != jkx::teamRequestMP_t::COUNT ) {
		ApplyForceMenuMP( true );
		idPlayer *local = gameLocal.GetLocalPlayer( );
		if ( request != jkx::teamRequestMP_t::COUNT && local && local->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( local )->TeamCommandMP( int( request ) );
		}
		return;
	}
	if ( key == control::FORCE || key == control::SABER ) {
		ArenaMenuSoundMP( "button1" );
		setupReturnFocusMP = playerSetup.focus;
		ClosePlayerSetupMP( true );
		if ( key == control::SABER ) {
			OpenSaberEditorMP( &forceMenu );
		} else {
			PublishForceMenuMP( );
			const int hit = forceMenu.pointer ? forceMenu.Hit( ForceMenuUnitMP( ) ) : -1;
			if ( hit >= 0 && hit != forceMenu.selected ) {
				forceMenu.selected = hit;
				ArenaMenuSoundMP( "menuroam" );
			}
			if ( !forceMenu.Focusable( forceMenu.selected ) ) {
				forceMenu.Move( 1 );
			}
		}
		return;
	}
	if ( key == control::SIDE || key == control::ROLE ) {
		forceMenu.selected = key == control::SIDE ? jkx::forceMenu_t::Side : jkx::forceMenu_t::Jedi;
		AdjustForceMenuMP( step );
		if ( key == control::ROLE ) {
			return;
		}
	} else if ( key == control::COLOR ) {
		cvarSystem->SetCVarInteger( "color1", jkx::SetupColorMP( cvarSystem->GetCVarInteger( "color1" ), step ) );
	} else if ( key == control::SKIN || key == control::HEAD ) {
		if ( key == control::SKIN ) {
			playerSetup.skin = ( playerSetup.skin + step + 3 ) % 3;
			SetupHeadsMP( false );
			SelectSetupHeadMP( );
		} else if ( !SetupHeadInputMP( step, wheel, secondary, false ) ) {
			return;
		}
	}
	ArenaMenuSoundMP( "button1" );
}
