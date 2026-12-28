// Copyright (C) 2026 JKX
#include "SaberMenu.h"
#include "../../jk3/weapon/SaberPreview.h"
#include "../../hud/MenuCursor.h"
#include "../script/Campaign.h"

static float SetupLabelWidth( const char *text, int face );

namespace {
void SaberMulti( const char *label, const char *value, int x, int y, int width, int face, const idVec4 &color ) {
	// Item_Multi_Paint leaves eight units after the translated caption.
	const float offset = Min( SetupLabelWidth( label, face ), width * .62f ) + 8;
	const int	bottom = y + ( face == 3 ? 24 : 16 );
	SetupTextMP( label, x, y, offset - 8, color, face, 1, 0, y, bottom );
	SetupTextMP( value, x + offset, y, width - offset, color, face, 1, 0, y, bottom );
}

void SaberChoice( const char *label, int x, int y, int width, bool selected, bool focused, bool retained ) {
	if ( focused && !retained ) {
		SaberArt( "menu_buttonback", x, y, width, 16 );
	}
	SetupTextMP( label, x, y, width, focused || selected ? colorWhite : idVec4( .65f, .65f, 1, 1 ), 4, 1, 0, y,
				 y + 16 );
}

void CampaignSaberFrame( const jkx::campaignSaberMenu_t &menu, int row, int now ) {
	menu.motion.middle.PaintRect( now );
	menu.motion.bottom.PaintRect( now );
	menu.motion.style.PaintRect( now );
	const float				 height	  = menu.motion.middle.value;
	const float				 bottom	  = menu.motion.bottom.value;
	const float				 width	  = menu.motion.style.value;
	const float				 left	  = menu.motion.style.other;
	static const char *const images[] = {
		"sabermenu_back",			"sabermenu_box",	 "sabermenu_box_top", "sabermenu_box_middle",
		"sabermenu_box_bottom",		"menu_boxes_left",	 "menu_boxes_right",  "sabermenu_stylebox_left",
		"sabermenu_stylebox_right", "menu_blendbox",	 "menu_buttonback",	  "saber_icon_blue",
		"saber_icon_green",			"saber_icon_orange", "saber_icon_purple", "saber_icon_yellow" };
	BindSaberDocument( menu.document, "guis/hud/saber_campaign.rui", images, NULL,
					   sizeof( images ) / sizeof( images[ 0 ] ) );
	const bool dual = menu.type == 1;
	if ( menu.document ) {
		menu.document->SetStateBool( "styleOnly", menu.story == 7 );
		menu.document->SetStateBool( "creating", menu.creation );
		menu.document->SetStateBool( "dual", dual );
		menu.document->SetStateFloat( "boxHeight", height );
		menu.document->SetStateFloat( "boxBottom", bottom );
		menu.document->SetStateFloat( "styleWidth", width );
		menu.document->SetStateFloat( "styleLeft", left );
		menu.document->SetStateInt( "focusRow", row );
		menu.document->SetStateInt( "focusChoice", menu.option );
		for ( int i = 0; i < 10; ++i ) {
			const bool focused = row == 3 + i / 5 && menu.option == i % 5;
			menu.document->SetStateFloat( va( "swatch%dTint", i ), focused ? 1.f : .75f );
			menu.document->SetStateFloat( va( "swatch%d", i ), focused ? 2.f : 1.f );
		}
		menu.document->StateChanged( now );
		menu.document->Redraw( now );
		renderSystem->SetUseUIViewportFor2D( false );
		return;
	}
	SaberArt( "sabermenu_back", 0, 0, 640, 480 );
	if ( menu.story == 7 ) {
		for ( int i = 0; i < 2; ++i ) {
			const int y = 53 + i * 65;
			SaberArt( "sabermenu_stylebox_left", 127, y, 198, 40 );
			SaberArt( "sabermenu_stylebox_right", 325, y, 198, 40 );
		}
		ForcePanelMP( 127, 160, 395, 64, idVec4( 0, 0, .35f, .7f ) );
		SaberBorderMP( 127, 160, 395, 64, idVec4( 0, 0, .8f, 1 ) );
		return;
	}
	SaberArt( "sabermenu_box", 4, 66, 219, 165 );
	for ( int i = 0; i < 2; ++i ) {
		const int x = i ? 418 : 212;
		SaberArt( "sabermenu_box_top", x, 66, 219, 60 );
		if ( height > 0 ) {
			SaberArt( "sabermenu_box_middle", x, 126, 219, height );
		}
		SaberArt( "sabermenu_box_bottom", x, bottom, 219, 60 );
	}
	SaberArt( "menu_boxes_left", 0, -60, 320, 160 );
	SaberArt( "menu_boxes_right", 320, -60, 320, 160 );
	if ( width > 0 ) {
		SaberArt( "sabermenu_stylebox_left", left, 183, width, 40 );
		SaberArt( "sabermenu_stylebox_right", 425, 183, width, 40 );
	}

	for ( int i = 0; i < ( dual ? 10 : 5 ); ++i ) {
		const float light = row == 3 + i / 5 && menu.option == i % 5 ? 2.f : 1.f;
		SaberBorderMP( 446 + 34 * ( i % 5 ), i < 5 ? 124 : 170, 24, 24,
					   idVec4( .33f * light, .33f * light, .5f * light, 1 ) );
	}
}
}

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
	CampaignSaberFrame( menu, row, now );
	if ( menu.story == 7 ) {
		if ( !menu.document ) {
			SaberArt( "menu_blendbox", 100, 26, 440, 24 );
		}
		SetupTextMP( SaberLabel( 54 ), 325, 29, 430, colorWhite, 3, .8f, 1, 26, 50 );
		if ( !menu.document && row == 5 ) {
			SaberArt( "menu_buttonback", 180, 124, 380, 26 );
		}
		SaberMulti( SaberLabel( 55 ), SaberLabel( 33 + menu.currentStyle ), 140, 60, 380, 3, blue );
		SaberMulti( SaberLabel( 56 ), SaberLabel( 33 + menu.style ), 140, 125, 380, 3,
					row == 5 ? colorWhite : idVec4( .615f, .615f, .956f, 1 ) );
		jkxCampaign::StyleDescription( SaberLabel( menu.style == 1 ? 57 : 58 ) );
	} else {
		if ( !menu.document ) {
			SaberArt( "menu_blendbox", 100, 48, 440, 20 );
		}
		SetupTextMP( SaberLabel( menu.upgrade ? 30 : 0 ), 325, 49, 430, colorWhite, 3, .7f, 1, 48, 68 );
		SetupTextMP( SaberLabel( 1 ), 32, 96, 160, blue, 3, 1, 0, 96, 120 );
		SetupTextMP( SaberLabel( 31 ), 240, 96, 160, blue, 3, 1, 0, 96, 120 );
		SetupTextMP( SaberLabel( 7 ), 446, 96, 160, blue, 3, 1, 0, 96, 120 );
		for ( int i = 0; i < 3; ++i ) {
			if ( menu.upgrade != 2 && i != menu.type ) {
				continue;
			}
			SaberChoice( SaberLabel( 2 + i ), 32, 132 + i * 20, 160, menu.type == i, !row && menu.option == i,
						 menu.document != NULL );
		}
		static const char *const icons[] = { "blue", "green", "orange", "purple", "yellow" };
		for ( int hand = 0; hand < ( dual ? 2 : 1 ); ++hand ) {
			const int y = 130 + hand * 20;
			if ( !menu.document && row == 1 + hand ) {
				SaberArt( "menu_buttonback", 210, y, 210, 20 );
			}
			SaberMulti( SaberLabel( 5 + hand ), HiltLabel( menu.Hilt( hand ) ), 240, y + 2, 160, 4,
						row == 1 + hand ? colorWhite : option );
			if ( menu.document ) {
				continue;
			}
			const int top = hand ? 170 : 124;
			for ( int i = 0; i < 5; ++i ) {
				const int  x	 = 446 + 34 * i;
				const bool focus = row == 3 + hand && menu.option == i;
				const float tint  = focus ? 1.f : .75f;
				renderSystem->SetColor( idVec4( tint, tint, tint, 1 ) );
				renderSystem->DrawStretchPic(
					x + 1, top + 1, 22, 22, 0, 0, 1, 1,
					declManager->FindMaterial( va( "jk3/saber_menu/saber_icon_%s", icons[ i ] ) ) );
			}
		}
		renderSystem->SetColor( colorWhite );
		// saber.menu only paints the creation default or a fixed final
		// style here. The interactive reward belongs to saberstyle.menu.
		if ( !menu.type && !menu.upgrade ) {
			SaberMulti( SaberLabel( 33 ), SaberLabel( 35 ), 240, 190, 380, 3, option );
		} else if ( !menu.type && menu.fixedStyle ) {
			SetupTextMP( SaberLabel( 36 + menu.style ), 240, 190, 380, option, 3, 1, 0, 190, 214 );
		}
	}
	const idStr first  = menu.Hilt( 0 );
	const idStr second = menu.Hilt( 1 );
	const bool	ready =
		jkxSaberPreview::DrawLoadout( player, idVec4( 12, 240, 615, 170 ),
									  dual		  ? 4
									  : menu.type ? 5
												  : 2,
									  first, second, menu.Color( 0 ), menu.Color( 1 ), PreviewYawJK3( 180, now, 20 ),
									  menu.story == 7 ? -110.0f : menu.motion.PrimaryY( now ) );
	if ( menu.creation ) {
		if ( !menu.document && row == 7 ) {
			SaberArt( "menu_buttonback", 59, 444, 130, 24 );
		}
		SetupTextMP( SaberLabel( 40 ), 124, 443, 130, row == 7 ? colorWhite : gold, 3, 1.1f, 1, 443, 468 );
	}
	if ( !menu.document && row == 6 ) {
		SaberArt( "menu_buttonback", 455, 444, 130, 24 );
	}
	SetupTextMP( SaberLabel( 41 ), 520, 443, 130, row == 6 ? colorWhite : gold, 3, 1, 1, 443, 468 );
	if ( menu.rejected || !ready || ( row >= 0 && row < 6 ) ) {
		const int desc = row == 0	? 43 + menu.option
						 : row == 5 ? ( menu.story == 7 ? 53 : 52 )
						 : row <= 2 ? 46 + row
									: 47 + row;
		SetupTextMP( SaberLabel( menu.rejected || !ready ? 24 : desc ), 320, 426, 580, idVec4( 1, .682f, 0, .8f ), 4, 1,
					 1, 420, 443 );
	}
	renderSystem->SetColor( colorWhite );
	if ( menu.pointer ) {
		jkx::DrawMenuCursor( true, false, menu.pointerX, menu.pointerY );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
