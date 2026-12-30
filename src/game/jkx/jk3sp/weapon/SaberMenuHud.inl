// Copyright (C) 2026 JKX
#include "SaberMenu.h"
#include "../../jk3/weapon/SaberPreview.h"
#include "../../hud/MenuCursor.h"

namespace {
void SaberMulti( retainedLabels_t &labels, const idStr &role, const char *label, const char *value, int x, int y,
				 int width, int face, const idVec4 &color ) {
	// Item_Multi_Paint leaves eight units after the translated caption.
	const int	bottom	= y + ( face == 3 ? 24 : 16 );
	const float advance = labels.type.Advance( label );
	const float caption = advance > 0 ? ( advance * labels.type.Pixels( bottom - y ) + 2 ) / labels.type.px
									  : SetupLabelWidth( label, face );
	const float offset	= Min( caption, width * .62f ) + 8;
	labels( role, label, x, y, offset - 8, color, face, 1, 0, y, bottom );
	labels( role + "Value", value, x + offset, y, width - offset, color, face, 1, 0, y, bottom );
}

// saberstyle.menu has a 392x60 text area. Preserve the localized heading
// and blank line, then fit the paragraph to the available rows. Break long
// words at complete UTF-8 characters, including languages without spaces.
void SaberStyleParagraph( retainedLabels_t &labels, const char *text ) {
	const controlTypeface_t type( true );
	const char			   *at = text;
	idStr					lines[ 8 ];
	int						count = 0;
	const float				limit = ( 392 * type.px - 2 ) / type.Pixels( 10 );
	while ( *at && count < 8 ) {
		while ( *at == ' ' ) {
			++at;
		}
		const char *start = at;
		const char *space = nullptr;
		float		width = 0;
		while ( *at && *at != '\r' && *at != '\n' ) {
			const char *glyph = at++;
			while ( ( byte( *at ) & 0xc0 ) == 0x80 ) {
				++at;
			}
			width += Max( 0.f, type.Advance( idStr( glyph, 0, int( at - glyph ) ) ) );
			if ( width > limit && glyph != start && count < 7 ) {
				at = space ? space : glyph;
				break;
			}
			if ( *glyph == ' ' ) {
				space = at;
			}
		}
		lines[ count++ ] = idStr( start, 0, int( at - start ) );
		if ( *at == '\r' ) {
			++at;
		}
		if ( *at == '\n' ) {
			++at;
		}
	}
	const float height = Min( 17.f, 60.f / Max( 1, count ) );
	for ( int i = 0; i < count; ++i ) {
		const float y = 162 + i * height;
		labels( va( "styleLine%d", i ), lines[ i ], 130, y, 392, colorWhite, 4, .78f, 0, y, y + height );
	}
}

void CampaignSaberFrame( const jkx::campaignSaberMenu_t &menu, int row, int now ) {
	menu.motion.middle.PaintRect( now );
	menu.motion.bottom.PaintRect( now );
	menu.motion.style.PaintRect( now );
	const float				 height	  = menu.motion.middle.value;
	const float				 bottom	  = menu.motion.bottom.value;
	const float				 width	  = menu.motion.style.value;
	const float				 left	  = menu.motion.style.other;
	static const char *const images[] = { "sabermenu_back",			  "sabermenu_box",		  "sabermenu_box_top",
										  "sabermenu_box_middle",	  "sabermenu_box_bottom", "sabermenu_stylebox_left",
										  "sabermenu_stylebox_right", "menu_blendbox",		  "menu_buttonback",
										  "saber_icon_blue",		  "saber_icon_green",	  "saber_icon_orange",
										  "saber_icon_purple",		  "saber_icon_yellow" };
	BindSaberDocument( menu.document, "guis/hud/saber_campaign.rui", images, NULL,
					   sizeof( images ) / sizeof( images[ 0 ] ) );
	const bool dual = menu.type == 1;
	if ( !menu.document ) {
		return;
	}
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
	if ( !menu.document ) {
		renderSystem->SetUseUIViewportFor2D( viewport );
		return;
	}
	retainedLabels_t labels( *menu.document );
	labels.type.FitCanvas( );
	if ( menu.story == 7 ) {
		labels( "title", SaberLabel( 54 ), 325, 29, 430, colorWhite, 3, .8f, 1, 26, 50 );
		SaberMulti( labels, "current", SaberLabel( 55 ), SaberLabel( 33 + menu.currentStyle ), 140, 60, 380, 3, blue );
		SaberMulti( labels, "reward", SaberLabel( 56 ), SaberLabel( 33 + menu.style ), 140, 125, 380, 3,
					row == 5 ? colorWhite : idVec4( .615f, .615f, .956f, 1 ) );
		SaberStyleParagraph( labels, SaberLabel( menu.style == 1 ? 57 : 58 ) );
	} else {
		labels( "title", SaberLabel( menu.upgrade ? 30 : 0 ), 325, 49, 430, colorWhite, 3, .7f, 1, 48, 68 );
		labels( "type", SaberLabel( 1 ), 32, 96, 160, blue, 3, 1, 0, 96, 120 );
		labels( "hilt", SaberLabel( 31 ), 240, 96, 160, blue, 3, 1, 0, 96, 120 );
		labels( "blade", SaberLabel( 7 ), 446, 96, 160, blue, 3, 1, 0, 96, 120 );
		for ( int i = 0; i < 3; ++i ) {
			if ( menu.upgrade != 2 && i != menu.type ) {
				continue;
			}
			const int  y	 = 132 + i * 20;
			const bool focus = !row && menu.option == i;
			labels( va( "choice%d", i ), SaberLabel( 2 + i ), 32, y, 160, focus || menu.type == i ? colorWhite : option,
					4, 1, 0, y, y + 16 );
		}
		for ( int hand = 0; hand < ( dual ? 2 : 1 ); ++hand ) {
			SaberMulti( labels, hand ? "secondary" : "primary", SaberLabel( 5 + hand ), HiltLabel( menu.Hilt( hand ) ),
						240, 132 + hand * 20, 160, 4, row == 1 + hand ? colorWhite : option );
		}
		// saber.menu only paints the creation default or a fixed final
		// style here. The interactive reward belongs to saberstyle.menu.
		if ( !menu.type && !menu.upgrade ) {
			SaberMulti( labels, "stance", SaberLabel( 33 ), SaberLabel( 35 ), 240, 190, 380, 3, option );
		} else if ( !menu.type && menu.fixedStyle ) {
			labels( "stance", SaberLabel( 36 + menu.style ), 240, 190, 380, option, 3, 1, 0, 190, 214 );
		}
	}
	if ( menu.creation ) {
		labels( "back", SaberLabel( 40 ), 124, 443, 130, row == 7 ? colorWhite : gold, 3, 1.1f, 1, 443, 468 );
	}
	labels( "continue", SaberLabel( 41 ), 520, 443, 130, row == 6 ? colorWhite : gold, 3, 1, 1, 443, 468 );
	auto hint = [ & ]( int index ) {
		labels( "hint", SaberLabel( index ), 320, 426, 580, idVec4( 1, .682f, 0, .8f ), 4, 1, 1, 420, 443 );
	};
	if ( menu.rejected ) {
		hint( 24 );
	} else if ( row >= 0 && row < 6 ) {
		hint( row == 0 ? 43 + menu.option : row == 5 ? ( menu.story == 7 ? 53 : 52 ) : row <= 2 ? 46 + row : 47 + row );
	}
	labels.Present( now );
	renderSystem->SetColor( colorWhite );
	const idStr first  = menu.Hilt( 0 );
	const idStr second = menu.Hilt( 1 );
	const bool	ready =
		jkxSaberPreview::DrawLoadout( player, idVec4( 12, 240, 615, 170 ),
									  dual		  ? 4
									  : menu.type ? 5
												  : 2,
									  first, second, menu.Color( 0 ), menu.Color( 1 ), PreviewYawJK3( 180, now, 20 ),
									  menu.story == 7 ? -110.0f : menu.motion.PrimaryY( now ) );
	// A failed load submits no preview scene. Replace the help line in
	// the same frame so stale hilt data never looks selectable.
	if ( !ready && !menu.rejected ) {
		hint( 24 );
		labels.Present( now );
	}
	renderSystem->SetColor( colorWhite );
	if ( menu.pointer ) {
		jkx::DrawMenuCursor( true, false, menu.pointerX, menu.pointerY, true );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
