// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../hud/ClassicHud.h"
#include "../../sp/hud/Datapad.h"
#include "../../sp/hud/MenuFocus.h"

#include "Moves.h"
#include "../../jk3/weapon/SaberPreview.h"

// Academy ui/datapad*.menu uses the Outcast inventory slot for Moves.
bool jkxDatapad::ClickJK3( int x, int y, int &selected, int &delta ) {
	return jkx::DatapadActionSP( jkx::datapadLayout_t( true, selected ).Hit( x, y ), selected, delta );
}

const char *jkxDatapad::ForceIconJK3( const char *icon ) {
	if ( !idStr::Icmp( icon, "heal" ) || !idStr::Icmp( icon, "telepathy" ) ) {
		return va( "jk3/classic/f_icon_lt_%s", icon );
	}
	if ( !idStr::Icmp( icon, "grip" ) || !idStr::Icmp( icon, "l1" ) ) {
		return va( "jk3/classic/f_icon_dk_%s", icon );
	}
	return va( "jk3/classic/f_icon_%s", icon );
}

// Keep the converted menu's hit and paint rectangles in the same grid.
static void PublishPadRect( idUserInterface &art, const char *name, const idVec4 &rect ) {
	for ( int i = 0; i < 4; ++i ) {
		art.SetStateFloat( va( "%s%d", name, i ), rect[ i ] );
	}
}

static void PaintPad( idUserInterface &art, bool background, bool controls ) {
	art.SetStateBool( "background", background );
	art.SetStateBool( "controls", controls );
	art.StateChanged( gameLocal.realClientTime );
	art.Redraw( gameLocal.realClientTime );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );
}

static void DrawMoves( idPlayer &player, idUserInterface &gui, idUserInterface &art, const jkx::datapadLayout_t &pad,
					   int control ) {
	const int				 category = gui.GetStateInt( "moves_category" );
	const int				 index	  = gui.GetStateInt( "datapad_index" );
	const bool				 type	  = control == jkx::PAD_CATEGORY;
	const bool				 list	  = control == jkx::PAD_LIST;
	const bool				 tab	  = control >= 0 && control <= jkx::PAD_RESUME;
	static const char *const hints[]  = { "AN_OVERVIEW_OF_MISSION", "VIEW_CURRENTLY_OWNED", "MOVES_DESC",
										  "VIEW_CURRENT_FORCE_POWERS", "RETURN_TO_GAME" };
	const char				*hint	  = tab ? hints[ control ] : type ? "CHOOSE_MOVE_DESC" : list ? "MOVE_DESC2" : NULL;
	const idDict			*strings  = gameLocal.FindEntityDefDict( "classic_moves_text", false );
	gui.SetStateString( "moves_hint", hint && strings ? common->GetLocalizedString( strings->GetString( hint ) ) : "" );
	const idVec4 box  = pad.Panel( "pad_moves_character_box", idVec4( 285, 38, 330, 360 ) );
	const float	 edge = pad.Border( "pad_moves_character_box_border", 2 );
	if ( jkx::MoveCategoryAvailable( player, category ) ) {
		idVec4 character = pad.Panel( "pad_moves_character", idVec4( 295, -30, 300, 340 ) );
		// The retail model rect extends above the screen. Fit the full
		// demonstration between the frame and the move description so
		// an overhead swing cannot paint over the datapad title.
		const float top = box.y + edge;
		if ( character.y < top && character.y + character.w > top ) {
			const float height = character.y + character.w - top;
			const float width  = character.z * height / character.w;
			character.Set( character.x + ( character.z - width ) * .5f, top, width, height );
		}
		jkxSaberPreview::Draw( player, character + idVec4( 1, 1, -2, -2 ), category,
							   player.spawnArgs.GetString( "sab_primary", "single_1" ),
							   player.spawnArgs.GetString( "sab_secondary" ), jkx::MoveAnimation( category, -1 ),
							   jkx::PreviewYawJK3( 180, Sys_Milliseconds( ), 50 ), index,
							   gui.GetStateBool( "moves_play" ) );
		gui.SetStateBool( "moves_play", false );
	}
	PublishPadRect( art, "typeTitle", pad.Panel( "pad_moves_move_titles_box", idVec4( 25, 47, 255, 23 ) ) );
	PublishPadRect( art, "typeBox", pad.Panel( "pad_moves_move_titles_outline", idVec4( 24, 68, 255, 30 ) ) );
	art.SetStateFloat( "typeBoxEdge", pad.Border( "pad_moves_move_titles_outline_border", 1 ) );
	PublishPadRect( art, "listTitle", pad.Panel( "pad_moves_moveslist_title_box", idVec4( 26, 110, 253, 23 ) ) );
	PublishPadRect( art, "characterBox", box );
	art.SetStateFloat( "characterBoxEdge", edge );
	PublishPadRect( art, "listBox", pad.Rect( jkx::PAD_LIST ) );
	art.SetStateFloat( "listBoxEdge", pad.Border( "pad_moves_border", 1 ) );
	art.SetStateBool( "listFocus", list );
	art.SetStateInt( "row", index );
	art.SetStateInt( "rowHeight", pad.RowHeight( ) );
	art.SetStateInt( "scrollWidth", jkx::movesScrollWidth );
}

void jkxDatapad::DrawJK3( idPlayer &player ) {
	idUserInterface *art = jkx::StatusDocument( jkx::STATUS_PAD );
	if ( !art ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );

	idUserInterface			  &gui	= *player.objectiveSystem;
	const int				   page = gui.GetStateInt( "datapad_page" );
	const jkx::datapadLayout_t pad( true, page );
	const int				   control = gui.GetStateInt( "datapad_hover", "-1" );
	art->SetStateInt( "page", page );
	if ( page == 2 ) {
		// The animated player and sabers sit between the menu background
		// and its list, character frame and moving scanlines.
		PaintPad( *art, true, false );
		DrawMoves( player, gui, *art, pad, control );
	} else if ( page != 0 ) {
		for ( int i = 0; i < 7; ++i ) {
			const char *icon = gui.GetStateString( va( "datapad_icon%d", i ) );
			art->SetStateString( va( "icon%d", i ), *icon ? va( "q4-decl/%s", icon ) : "" );
		}
		PublishPadRect( *art, "prev", pad.Rect( jkx::PAD_PREV ) );
		PublishPadRect( *art, "next", pad.Rect( jkx::PAD_NEXT ) );
		art->SetStateBool( "prevFocus", control == jkx::PAD_PREV );
		art->SetStateBool( "nextFocus", control == jkx::PAD_NEXT );
	}
	PublishPadRect( *art, "glow", pad.Glow( control ) );
	PaintPad( *art, page != 2, true );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
