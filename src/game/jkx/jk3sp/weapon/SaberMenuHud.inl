#include "SaberMenu.h"
#include "../script/Campaign.h"

// ui/saber.menu uses the full 640x480 canvas, unlike the arena popup.
void jkx::DrawCampaignSabers( idPlayer &player ) {
	const campaignSaberMenu_t &menu = *CampaignSaberMenu( );
	if ( player.health <= 0 || gameLocal.GameVariant( ) != gameVariant_t::JK3SP ) {
		CloseForceMenuMP( );
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idVec4 blue( .549f, .854f, 1, 1 );
	const idVec4 gold( 1, .682f, 0, 1 );
	const idVec4 option( .65f, .65f, 1, 1 );
	const int	 row  = menu.option < 0 ? -1 : menu.row;
	const bool	 dual = menu.type == 1;
	const int	 now  = Sys_Milliseconds( );
	SaberArt( "sabermenu_back", 0, 0, 640, 480 );
	if ( menu.story == 7 ) {
		SaberArt( "menu_blendbox", 100, 26, 440, 24 );
		jkxClassicMatchHud::Text( SaberLabel( 54 ), 320, 38, 430, blue, 1.4f );
		for ( int i = 0; i < 2; ++i ) {
			const int y = 53 + i * 65;
			SaberArt( "sabermenu_stylebox_left", 127, y, 198, 40 );
			SaberArt( "sabermenu_stylebox_right", 325, y, 198, 40 );
			const bool focus = i && row == 5;
			if ( focus ) {
				SaberArt( "menu_buttonback", 140, 125, 380, 24 );
			}
			jkxClassicMatchHud::Text( SaberLabel( 55 + i ), 247, y + 20, 200, i ? option : blue, 1.25f );
			jkxClassicMatchHud::Text( SaberLabel( 33 + ( i ? menu.style : menu.currentStyle ) ), 433, y + 20, 160,
									  focus ? colorWhite : blue, 1.25f );
		}
		ForcePanelMP( 127, 160, 395, 64, idVec4( 0, 0, .35f, .7f ) );
		jkxCampaign::StyleDescription( SaberLabel( menu.style == 1 ? 57 : 58 ) );
	} else {
		SaberArt( "sabermenu_box", 4, 66, 219, 165 );
		const float expansion = menu.motion.box.Paint( now, menu.type ? 1.0f : 0.0f, 20, 5 );
		const float height	  = 44 * expansion;
		for ( int i = 0; i < 2; ++i ) {
			const int x = i ? 418 : 212;
			SaberArt( "sabermenu_box_top", x, 66, 219, 60 );
			if ( height > 0 ) {
				SaberArt( "sabermenu_box_middle", x, 126, 219, height );
			}
			SaberArt( "sabermenu_box_bottom", x, 126 + height, 219, 60 );
		}
		SaberArt( "menu_boxes_left", 0, -60, 320, 160 );
		SaberArt( "menu_boxes_right", 320, -60, 320, 160 );
		SaberArt( "menu_blendbox", 100, 48, 440, 20 );
		jkxClassicMatchHud::Text( SaberLabel( menu.upgrade ? 30 : 0 ), 320, 58, 430, blue, 1.4f );
		jkxClassicMatchHud::Text( SaberLabel( 1 ), 112, 108, 170, blue, 1.35f );
		jkxClassicMatchHud::Text( SaberLabel( 31 ), 320, 108, 170, blue, 1.35f );
		jkxClassicMatchHud::Text( SaberLabel( 7 ), 526, 108, 170, blue, 1.35f );
		for ( int i = 0; i < 3; ++i ) {
			if ( menu.upgrade != 2 && i != menu.type ) {
				continue;
			}
			SaberChoice( SaberLabel( 2 + i ), 32, 132 + i * 20, 160, menu.type == i, !row && menu.option == i );
		}
		static const char *const icons[] = { "blue", "green", "orange", "purple", "yellow" };
		for ( int hand = 0; hand < ( dual ? 2 : 1 ); ++hand ) {
			const int y = 130 + hand * 20;
			if ( row == 1 + hand ) {
				SaberArt( "menu_buttonback", 210, y, 210, 20 );
			}
			jkxClassicMatchHud::Text( SaberLabel( 5 + hand ), 266, y + 10, 65, option, 1.1f );
			jkxClassicMatchHud::Text( HiltLabel( menu.Hilt( hand ) ), 352, y + 10, 103,
									  row == 1 + hand ? colorWhite : option, 1.2f );
			const int top = hand ? 170 : 124;
			for ( int i = 0; i < 5; ++i ) {
				const int  x	 = 446 + 34 * i;
				const bool focus = row == 3 + hand && menu.option == i;
				if ( focus ) {
					SaberArt( "menu_buttonback", x - 5, top, 34, 24 );
				}
				if ( i == menu.color[ hand ] ) {
					ForcePanelMP( x, top + 24, 24, 2, focus ? colorWhite : gold );
				}
				SaberArt( va( "saber_icon_%s", icons[ i ] ), x, top, 24, 24 );
			}
		}
		if ( expansion < 1 ) {
			const float width = 198 * ( 1 - expansion );
			SaberArt( "sabermenu_stylebox_left", 425 - width, 183, width, 40 );
			SaberArt( "sabermenu_stylebox_right", 425, 183, width, 40 );
		}
		if ( !menu.type ) {
			if ( row == 5 ) {
				SaberArt( "menu_buttonback", 240, 190, 380, 24 );
			}
			if ( menu.upgrade && !menu.alternate ) {
				jkxClassicMatchHud::Text( SaberLabel( 36 + menu.style ), 425, 202, 350, blue, 1.3f );
			} else {
				jkxClassicMatchHud::Text( SaberLabel( 33 ), 366, 202, 196, blue, 1.25f );
				jkxClassicMatchHud::Text( SaberLabel( 33 + menu.style ), 521, 202, 106, row == 5 ? colorWhite : option,
										  1.25f );
			}
		}
	}
	const idStr first  = menu.Hilt( 0 );
	const idStr second = menu.Hilt( 1 );
	const bool	ready =
		jkxSaberPreview::DrawLoadout( player, idVec4( 12, 240, 615, 170 ),
									  dual		  ? 4
									  : menu.type ? 5
												  : 2,
									  first, second, menu.Color( 0 ), menu.Color( 1 ), 180.0f + ( now / 20 ) % 360,
									  menu.motion.PrimaryY( now, false, dual ) );
	if ( row == 6 ) {
		SaberArt( "menu_buttonback", 455, 444, 130, 24 );
	}
	jkxClassicMatchHud::Text( SaberLabel( 41 ), 520, 456, 126, row == 6 ? colorWhite : gold, 1.3f );
	if ( menu.rejected || !ready || ( row >= 0 && row != 6 ) ) {
		const int desc = row == 0	? 43 + menu.option
						 : row == 5 ? ( menu.story == 7 ? 53 : 52 )
						 : row <= 2 ? 46 + row
									: 47 + row;
		jkxClassicMatchHud::Text( SaberLabel( menu.rejected || !ready ? 24 : desc ), 320, 425, 580, gold, 1.15f );
	}
	renderSystem->SetColor( colorWhite );
	if ( menu.pointer ) {
		renderSystem->DrawStretchPic( menu.pointerX, menu.pointerY, 24, 24, 0, 0, 1, 1,
									  declManager->FindMaterial( "jk3/classic/cursor1" ) );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
