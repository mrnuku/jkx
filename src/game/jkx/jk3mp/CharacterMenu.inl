// Included with the arena menu input owner in SysCmds.cpp.
#include "CharacterMenu.h"
#include "../mp/SetupLayout.h"
static const char *const tintCvarsJK3MP[] = { "char_color_red", "char_color_green", "char_color_blue" };

// UI_UpdateCharacter resets all four feeders on a species change.
// Skin lists differ between models, so carrying an index across is unsafe.
bool jkx::characterMenuJK3MP_t::SelectSpecies( const idDict &page, int index, const idStr &request ) {
	const idStr	  model	  = page.GetString( va( "species%d", index ) );
	const idDict *choices = gameLocal.FindEntityDefDict( "appearance_" + model, false );
	if ( !choices || model.IsEmpty( ) ) {
		return false;
	}
	characterMenuJK3MP_t draft;
	draft.profile = choices;
	draft.family  = model;
	draft.species = index;
	draft.tab	  = tab;
	if ( !request.IsEmpty( ) ) {
		for ( int channel = 0; channel < 3; ++channel ) {
			draft.color[ channel ] =
				page.GetBool( "campaign" ) ? color[ channel ] : cvarSystem->GetCVarFloat( tintCvarsJK3MP[ channel ] );
		}
	} else {
		draft.color = choices->GetVector( "tint_0" );
	}
	for ( int list = 0; list < 4; ++list ) {
		int &size = draft.count[ list ];
		while ( *draft.Choice( list, size ) ) {
			const idStr choice = draft.Choice( list, size );
			if ( list == 3 ) {
				if ( draft.color == choices->GetVector( va( "tint_%d", size ) ) ) {
					draft.selected[ list ] = size;
				}
			} else if ( request.Find( ( list == 0 ? idStr( "/" ) : idStr( "|" ) ) + choice + ( list == 2 ? "" : "|" ),
									  false ) >= 0 ) {
				draft.selected[ list ] = size;
			}
			++size;
		}
		if ( !size ) {
			return false;
		}
	}
	if ( !declManager->FindSkin( draft.Skin( ), false ) ) {
		return false;
	}
	*this = draft;
	return true;
}

static void OpenCharacterJK3( const idPlayer *campaign ) {
	const idDict *page = gameLocal.FindEntityDefDict( campaign ? "jk3/hud/character" : "jk3/hud/player_custom", false );
	if ( !page || !forceMenu.academy ) {
		return;
	}
	jkx::characterMenuJK3MP_t draft;
	idStr					  request;
	if ( campaign ) {
		// ui/character.menu opens on Torso. A loaded character takes
		// precedence over the console defaults and multiplayer userinfo.
		jkx::characterSelection_t current;
		current.Read( campaign->spawnArgs );
		request		= current.model + "/" + current.head + "|" + current.torso + "|" + current.legs;
		draft.color = current.color;
		draft.tab	= 1;
	} else {
		request = cvarSystem->GetCVarString( "model" );
	}
	const int	slash	= request.Find( '/' );
	const idStr family	= slash > 0 && request.Find( '|' ) > slash ? request.Left( slash ) : idStr( "jedi_tf" );
	int			species = 0;
	for ( int i = 0; i < page->GetInt( "speciescount" ); ++i ) {
		if ( !family.Icmp( page->GetString( va( "species%d", i ) ) ) ) {
			species = i;
			break;
		}
	}
	if ( !draft.SelectSpecies( *page, species, request.IsEmpty( ) ? idStr( "default" ) : request ) ) {
		gameLocal.Warning( "Could not load Academy character choices for %s", family.c_str( ) );
		return;
	}
	setupReturnFocusMP = playerSetup.focus;
	ClosePlayerSetupMP( true );
	playerSetup.page	  = page;
	playerSetup.character = draft;
	for ( int i = 0; i < 4; ++i ) {
		playerSetup.character.first[ i ] = playerSetup.CharacterScroll( i ).Reveal( draft.selected[ i ] );
	}
	StepSetupMP( 1, false );
	if ( forceMenu.pointer ) {
		FocusSetupPointerMP( );
	}
	ArenaMenuSoundMP( "button1" );
}

static void ReturnCharacterJK3MP( bool apply ) {
	const jkx::characterMenuJK3MP_t &draft = playerSetup.character;
	if ( playerSetup.page->GetBool( "campaign" ) ) {
		if ( apply ) {
			jkx::characterSelection_t selection;
			selection.model	 = draft.family;
			selection.head	 = draft.Choice( 0, draft.selected[ 0 ] );
			selection.torso	 = draft.Choice( 1, draft.selected[ 1 ] );
			selection.legs	 = draft.Choice( 2, draft.selected[ 2 ] );
			selection.color	 = draft.color;
			idPlayer *player = gameLocal.GetLocalPlayer( );
			if ( !player || !jkx::ChangePlayerModel( *player, selection ) ) {
				return;
			}
		}
		jkx::CloseForceMenuMP( );
		if ( apply ) {
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, "saberMenu create" );
		}
		return;
	}
	if ( apply ) {
		// UI_UpdateCharacterCvars commits the composite skin and tint together.
		const idStr model = draft.family + "/" + draft.Parts( "|" );
		if ( model.Length( ) >= 64 || !declManager->FindSkin( draft.Skin( ), false ) ) {
			gameLocal.Warning( "Invalid Academy character %s", model.c_str( ) );
			return;
		}
		cvarSystem->SetCVarString( "model", model );
		for ( int channel = 0; channel < 3; ++channel ) {
			cvarSystem->SetCVarInteger( tintCvarsJK3MP[ channel ], int( draft.color[ channel ] ) );
		}
	}
	ClosePlayerSetupMP( false );
	if ( !OpenPlayerSetupMP( ) ) {
		jkx::CloseForceMenuMP( );
	} else {
		ArenaMenuSoundMP( "button1" );
	}
}

static void CharacterListJK3MP( int list, const idStr &item, int step, bool wheel, bool secondary, bool page ) {
	jkx::characterMenuJK3MP_t &draft  = playerSetup.character;
	const jkx::setupScrollMP_t scroll = playerSetup.CharacterScroll( list );
	if ( wheel ) {
		draft.first[ list ] = scroll.Clamp( scroll.first + step );
		return;
	}
	int index = scroll.Navigate( draft.selected[ list ], step, false, page );
	if ( forceMenu.pointer ) {
		const idVec4 rect = playerSetup.Rect( item );
		const int	 x	  = int( forceMenu.mouseX - rect.x );
		if ( forceMenu.mouseY >= rect.y + rect.w - 16 ) {
			const int delta		= scroll.Step( x );
			draft.first[ list ] = scroll.Clamp( scroll.first + delta );
			if ( !secondary && ( delta == 1 || delta == -1 || ( x >= scroll.Thumb( ) && x < scroll.Thumb( ) + 16 ) ) ) {
				draft.capture		 = list;
				playerSetup.dragging = true;
				const int now		 = gameLocal.realClientTime;
				playerSetup.repeat.Begin( delta, 0, now );
			}
			return;
		}
		if ( x < 1 || x > scroll.MaxPage( ) * scroll.cell ) {
			return;
		}
		index = scroll.first + ( x - 1 ) / scroll.cell;
	}
	if ( index < 0 || index >= draft.count[ list ] ) {
		return;
	}
	const int previous	   = draft.selected[ list ];
	draft.selected[ list ] = index;
	if ( list == 3 ) {
		draft.color = draft.profile->GetVector( va( "tint_%d", index ) );
	} else if ( !declManager->FindSkin( draft.Skin( ), false ) ) {
		draft.selected[ list ] = previous;
		return;
	}
	draft.first[ list ] = page ? scroll.PageFirst( index ) : scroll.Reveal( index );
	ArenaMenuSoundMP( list == 3 ? "choose_color" : list == 1 ? "choose_torso" : "choose_head" );
}

static void CharacterInputJK3MP( const char *action, bool move, bool secondary ) {
	jkx::characterMenuJK3MP_t &draft = playerSetup.character;
	if ( !idStr::Icmp( action, "escape" ) ||
		 ( forceMenu.pointer && !move && !SetupContainsMP( playerSetup.page->GetVec4( "rect" ) ) ) ) {
		ReturnCharacterJK3MP( false );
		return;
	}
	if ( playerSetup.dragging && move && draft.capture >= 0 ) {
		if ( !playerSetup.repeat.step ) {
			const jkx::setupScrollMP_t scroll = playerSetup.CharacterScroll( draft.capture );
			draft.first[ draft.capture ] =
				scroll.Drag( int( forceMenu.mouseX - playerSetup.Rect( playerSetup.Key( playerSetup.focus ) ).x ) );
		}
		return;
	}
	playerSetup.dragging = false;
	draft.capture		 = -1;
	if ( forceMenu.pointer ) {
		FocusSetupPointerMP( );
		if ( move || playerSetup.hover < 0 ) {
			return;
		}
	}
	const idStr item  = playerSetup.Key( playerSetup.focus );
	const int	list  = draft.List( item );
	const bool	wheel = !idStr::Icmp( action, "wheelup" ) || !idStr::Icmp( action, "wheeldown" );
	const int	step  = secondary || !idStr::Icmp( action, "left" ) || !idStr::Icmp( action, "wheelup" ) ? -1 : 1;
	if ( !idStr::Icmp( action, "up" ) || !idStr::Icmp( action, "down" ) || !idStr::Icmp( action, "tab" ) ||
		 ( wheel && list < 0 ) ) {
		StepSetupMP( !idStr::Icmp( action, "up" ) ? -1 : step, true );
		return;
	}
	if ( !playerSetup.Active( forceMenu, item ) ) {
		return;
	}
	const bool accept = forceMenu.pointer || !idStr::Icmp( action, "enter" );
	const int  jump	  = list >= 0 ? SetupListPageMP( action ) : 0;
	if ( list >= 0 ) {
		const int edge = SetupListEdgeMP( action, playerSetup.CharacterScroll( list ) );
		if ( edge >= 0 ) {
			draft.first[ list ] = edge;
			return;
		}
	}
	if ( !jump && !accept && !wheel && idStr::Icmp( action, "left" ) && idStr::Icmp( action, "right" ) ) {
		return;
	}
	if ( list >= 0 ) {
		CharacterListJK3MP( list, item, jump ? jump : step, wheel, secondary, jump != 0 );
	} else if ( !item.Icmp( "speciesbut" ) ) {
		const int count = playerSetup.page->GetInt( "speciescount" );
		if ( count > 0 && draft.SelectSpecies( *playerSetup.page, ( draft.species + step + count ) % count, "" ) ) {
			ArenaMenuSoundMP( "button1" );
		}
	} else if ( accept && draft.Tab( item ) >= 0 ) {
		draft.tab = draft.Tab( item );
		ArenaMenuSoundMP( "button1" );
	} else if ( accept ) {
		ReturnCharacterJK3MP( !item.Icmp( "applycurrent" ) || !item.Icmp( "next" ) );
	}
}
