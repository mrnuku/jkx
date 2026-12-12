#include "../../../Game_local.h"
#include "Datapad.h"

// Academy ui/datapad*.menu. Page 2 is Outcast inventory only.
// Leave the retail Moves button area inactive until saber previews are supported.
bool jkxDatapad::ClickJK3( int x, int y, int &selected, int &delta ) {
	if ( y >= 420 && y < 445 ) {
		if ( x >= 20 && x < 140 ) {
			selected = 0;
		} else if ( x >= 140 && x < 260 ) {
			selected = 1;
		} else if ( x >= 260 && x < 380 ) {
			selected = 3;
		} else if ( x >= 500 && x < 620 ) {
			return true;
		}
	} else if ( selected != 0 && y >= 382 && y < 408 ) {
		if ( x >= 245 && x < 277 ) {
			delta = -1;
		} else if ( x >= 364 && x < 396 ) {
			delta = 1;
		}
	}
	return false;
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

void jkxDatapad::DrawJK3( idPlayer &player ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );
	DrawPadPic( "jk3/classic/datapad", 0, 0, 640, 480 );
	idUserInterface &gui  = *player.objectiveSystem;
	const int		 x	  = gui.GetStateInt( "datapad_x", "320" );
	const int		 y	  = gui.GetStateInt( "datapad_y", "380" );
	const int		 page = gui.GetStateInt( "datapad_page" );
	if ( page != 0 ) {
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
			const bool hover = x >= left && x < left + 32 && y >= 382 && y < 408;
			DrawPadPic( va( "jk3/classic/dp_arrow_%s%s", i ? "r" : "l", hover ? "on" : "" ), left, 382, 32, 26 );
		}
	}
	if ( y >= 420 && y < 445 && ( ( x >= 20 && x < 380 ) || ( x >= 500 && x < 620 ) ) ) {
		DrawPadPic( "jk3/classic/menu_buttonback", 20 + 120 * ( ( x - 20 ) / 120 ), 420, 120, 25 );
	}
	DrawPadPic( "jk3/classic/scanlines", 0, 0, 640, 640 );
	DrawPadPic( "jk3/classic/cursor1", x, y, 48, 48 );
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
