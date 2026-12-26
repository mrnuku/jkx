#include "../../../Game_local.h"
#include "Datapad.h"
#include "MenuFocus.h"

#include "Moves.h"
#include "../../weapon/SaberPreview.h"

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

static void DrawPadPic( const char *material, float x, float y, float width, float height ) {
	renderSystem->DrawStretchPic( x, y, width, height, 0, 0, 1, 1, declManager->FindMaterial( material ) );
}

static void DrawPadPic( const char *material, const idVec4 &rect ) {
	DrawPadPic( material, rect.x, rect.y, rect.z, rect.w );
}

static void PadBorder( const idVec4 &rect, float thickness ) {
	const float x = rect.x, y = rect.y, w = rect.z, h = rect.w;
	if ( thickness <= 0 ) {
		return;
	}
	DrawPadPic( "_white", x, y, w, thickness );
	DrawPadPic( "_white", x, y + h - thickness, w, thickness );
	DrawPadPic( "_white", x, y + thickness, thickness, h - 2 * thickness );
	DrawPadPic( "_white", x + w - thickness, y + thickness, thickness, h - 2 * thickness );
}

static void DrawMoves( idPlayer &player, idUserInterface &gui, const jkx::datapadLayout_t &pad, int control ) {
	const int				 category = gui.GetStateInt( "moves_category" );
	const int				 index	  = gui.GetStateInt( "datapad_index" );
	const bool				 type	  = control == jkx::PAD_CATEGORY;
	const bool				 list	  = control == jkx::PAD_LIST;
	const bool				 tab	  = control >= 0 && control <= jkx::PAD_RESUME;
	static const char *const hints[]  = { "AN_OVERVIEW_OF_MISSION", "VIEW_CURRENTLY_OWNED", "MOVES_DESC",
										  "VIEW_CURRENT_FORCE_POWERS", "RETURN_TO_GAME" };
	const char				*hint	  = tab ? hints[ control ] : type ? "CHOOSE_MOVE_DESC" : list ? "MOVE_DESC2" : NULL;
	const idDict *strings = gameLocal.FindEntityDefDict( "classic_moves_text", false );
	gui.SetStateString( "moves_hint", hint && strings ? common->GetLocalizedString( strings->GetString( hint ) ) : "" );
	if ( jkx::MoveCategoryAvailable( player, category ) ) {
		const idVec4 character = pad.Panel( "pad_moves_character", idVec4( 295, -30, 300, 340 ) );
		jkxSaberPreview::Draw( player, character + idVec4( 1, 1, -2, -2 ), category,
							   player.spawnArgs.GetString( "sab_primary", "single_1" ),
							   player.spawnArgs.GetString( "sab_secondary" ), jkx::MoveAnimation( category, -1 ),
							   180 + ( Sys_Milliseconds( ) / 50 ) % 360, index, gui.GetStateBool( "moves_play" ) );
		gui.SetStateBool( "moves_play", false );
	}
	renderSystem->SetColor( idVec4( 0, 0, 0.6f, 1 ) );
	DrawPadPic( "_white", pad.Panel( "pad_moves_move_titles_box", idVec4( 25, 47, 255, 23 ) ) );
	PadBorder( pad.Panel( "pad_moves_move_titles_outline", idVec4( 24, 68, 255, 30 ) ),
			   pad.Border( "pad_moves_move_titles_outline_border", 1 ) );
	DrawPadPic( "_white", pad.Panel( "pad_moves_moveslist_title_box", idVec4( 26, 110, 253, 23 ) ) );
	PadBorder( pad.Panel( "pad_moves_character_box", idVec4( 285, 38, 330, 360 ) ),
			   pad.Border( "pad_moves_character_box_border", 2 ) );
	const idVec4 rect = pad.Rect( jkx::PAD_LIST );
	renderSystem->SetColor( idVec4( 0, 0, 0.5f, 0.25f ) );
	DrawPadPic( "_white", rect );
	renderSystem->SetColor( list ? colorWhite : idVec4( 0, 0, 0.8f, 1 ) );
	PadBorder( rect, pad.Border( "pad_moves_border", 1 ) );
	if ( index >= 0 ) {
		renderSystem->SetColor( idVec4( 0.5f, 0.5f, 0.5f, 0.5f ) );
		const int height = pad.RowHeight( );
		// Item_ListBox_Paint fills the selected row inside the text
		// column, leaving the scrollbar and outside border untouched.
		DrawPadPic( "_white", rect.x + 3, rect.y + 3 + height * index, rect.z - jkx::movesScrollWidth - 4, height + 2 );
	}
	renderSystem->SetColor( colorWhite );
}

void jkxDatapad::DrawJK3( idPlayer &player ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );

	idUserInterface &gui  = *player.objectiveSystem;
	const int		 x	  = gui.GetStateInt( "datapad_x", "320" );
	const int		 y	  = gui.GetStateInt( "datapad_y", "380" );
	const int		 page = gui.GetStateInt( "datapad_page" );
	const jkx::datapadLayout_t pad( true, page );
	const int				   control = gui.GetStateInt( "datapad_hover", "-1" );
	DrawPadPic( page == 2 ? "jk3/classic/datapad2" : "jk3/classic/datapad", 0, 0, 640, 480 );
	if ( page == 2 ) {
		DrawMoves( player, gui, pad, control );
	} else if ( page != 0 ) {
		for ( int i = -3; i <= 3; ++i ) {
			const char *icon = gui.GetStateString( va( "datapad_icon%d", i + 3 ) );
			if ( !icon[ 0 ] ) {
				continue;
			}
			const int size	 = i ? 40 : ( page == 3 ? 70 : 80 );
			const int center = 320 + i * 72 + ( i == 0 ? 0 : ( i < 0 ? -48 : 48 ) );
			const int halfSize = size / 2;
			DrawPadPic( icon, center - halfSize, 360 - halfSize, size, size );
		}
		for ( int i = 0; i < 2; ++i ) {
			const int	 arrow = i ? jkx::PAD_NEXT : jkx::PAD_PREV;
			const idVec4 rect  = pad.Rect( arrow );
			DrawPadPic( va( "jk3/classic/dp_arrow_%s%s", i ? "r" : "l", control == arrow ? "on" : "" ), rect );
		}
	}
	const idVec4 glow = pad.Glow( control );
	if ( glow.z > 0 && glow.w > 0 ) {
		DrawPadPic( "jk3/classic/menu_buttonback", glow );
	}
	DrawPadPic( "jk3/classic/scanlines", 0, 0, 640, 640 );
	DrawPadPic( "jk3/classic/cursor1", x, y, 48, 48 );
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
