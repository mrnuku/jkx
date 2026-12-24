#include "../../../Game_local.h"
#include "Datapad.h"
#include "MenuFocus.h"

#include "Moves.h"
#include "../../weapon/SaberPreview.h"

// Academy ui/datapad*.menu uses the Outcast inventory slot for Moves.
bool jkxDatapad::ClickJK3( int x, int y, int &selected, int &delta ) {
	return jkx::DatapadActionSP( jkx::DatapadControlSP( true, selected, x, y ), selected, delta );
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

static void DrawPadPic( const char *material, int x, int y, int width, int height ) {
	renderSystem->DrawStretchPic( x, y, width, height, 0, 0, 1, 1, declManager->FindMaterial( material ) );
}

static void PadBorder( int x, int y, int w, int h, int thickness ) {
	DrawPadPic( "_white", x, y, w, thickness );
	DrawPadPic( "_white", x, y + h - thickness, w, thickness );
	DrawPadPic( "_white", x, y + thickness, thickness, h - 2 * thickness );
	DrawPadPic( "_white", x + w - thickness, y + thickness, thickness, h - 2 * thickness );
}

static void DrawMoves( idPlayer &player, idUserInterface &gui, int x, int y ) {
	const int				 category = gui.GetStateInt( "moves_category" );
	const int				 index	  = gui.GetStateInt( "datapad_index" );
	const bool				 type	  = jkx::DatapadControlSP( true, 2, x, y ) == jkx::PAD_CATEGORY;
	const bool				 list	  = jkx::DatapadControlSP( true, 2, x, y ) == jkx::PAD_LIST;
	const bool				 tab =
		jkx::MenuRectSP( x, y, 20, 420, 600, 25 ) && jkx::DatapadControlSP( true, 2, x, y ) != jkx::PAD_NONE;
	static const char *const hints[]  = { "AN_OVERVIEW_OF_MISSION", "VIEW_CURRENTLY_OWNED", "VIEW_CURRENT_FORCE_POWERS",
										  "MOVES_DESC", "RETURN_TO_GAME" };
	const char	 *hint	  = tab ? hints[ ( x - 20 ) / 120 ] : type ? "CHOOSE_MOVE_DESC" : list ? "MOVE_DESC2" : NULL;
	const idDict *strings = gameLocal.FindEntityDefDict( "classic_moves_text", false );
	gui.SetStateString( "moves_hint", hint && strings ? common->GetLocalizedString( strings->GetString( hint ) ) : "" );
	if ( jkx::MoveCategoryAvailable( player, category ) ) {
		jkxSaberPreview::Draw( player, idVec4( 296, -29, 298, 338 ), category,
							   player.spawnArgs.GetString( "sab_primary", "single_1" ),
							   player.spawnArgs.GetString( "sab_secondary" ), jkx::MoveAnimation( category, -1 ),
							   180 + ( Sys_Milliseconds( ) / 50 ) % 360, index, gui.GetStateBool( "moves_play" ) );
		gui.SetStateBool( "moves_play", false );
	}
	renderSystem->SetColor( idVec4( 0, 0, 0.6f, 1 ) );
	DrawPadPic( "_white", 25, 47, 255, 23 );
	PadBorder( 24, 68, 255, 30, 1 );
	DrawPadPic( "_white", 26, 110, 253, 23 );
	PadBorder( 285, 38, 330, 360, 2 );
	renderSystem->SetColor( idVec4( 0, 0, 0.5f, 0.25f ) );
	DrawPadPic( "_white", 25, 130, 253, 250 );
	renderSystem->SetColor( list ? colorWhite : idVec4( 0, 0, 0.8f, 1 ) );
	PadBorder( 25, 130, 253, 250, 1 );
	if ( index >= 0 ) {
		renderSystem->SetColor( idVec4( 0.5f, 0.5f, 0.5f, 0.5f ) );
		PadBorder( 26, 131 + 16 * index, 251, 16, 1 );
	}
	renderSystem->SetColor( colorWhite );
	if ( type ) {
		DrawPadPic( "jk3/classic/menu_buttonback", 0, 73, 320, 24 );
	}
}

void jkxDatapad::DrawJK3( idPlayer &player ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );

	idUserInterface &gui  = *player.objectiveSystem;
	const int		 x	  = gui.GetStateInt( "datapad_x", "320" );
	const int		 y	  = gui.GetStateInt( "datapad_y", "380" );
	const int		 page = gui.GetStateInt( "datapad_page" );
	DrawPadPic( page == 2 ? "jk3/classic/datapad2" : "jk3/classic/datapad", 0, 0, 640, 480 );
	if ( page == 2 ) {
		DrawMoves( player, gui, x, y );
	} else if ( page != 0 ) {
		for ( int i = -3; i <= 3; ++i ) {
			const char *icon = gui.GetStateString( va( "datapad_icon%d", i + 3 ) );
			if ( !icon[ 0 ] ) {
				continue;
			}
			const int size	 = i ? 40 : ( page == 3 ? 70 : 80 );
			const int center = 320 + i * 72 + ( i == 0 ? 0 : ( i < 0 ? -48 : 48 ) );
			DrawPadPic( icon, center - size / 2, 360 - size / 2, size, size );
		}
		for ( int i = 0; i < 2; ++i ) {
			const int  left	 = i ? 364 : 245;
			const bool hover = jkx::MenuRectSP( x, y, left, 382, 32, 26 );
			DrawPadPic( va( "jk3/classic/dp_arrow_%s%s", i ? "r" : "l", hover ? "on" : "" ), left, 382, 32, 26 );
		}
	}
	if ( y > 420 && jkx::DatapadControlSP( true, page, x, y ) != jkx::PAD_NONE ) {
		DrawPadPic( "jk3/classic/menu_buttonback", 10 + 120 * ( ( x - 20 ) / 120 ), 419, 150, 30 );
	}
	DrawPadPic( "jk3/classic/scanlines", 0, 0, 640, 640 );
	DrawPadPic( "jk3/classic/cursor1", x, y, 48, 48 );
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
