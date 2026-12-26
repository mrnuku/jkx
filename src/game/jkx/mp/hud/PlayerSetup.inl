#include "../../hud/MenuPaint.h"
#include "../SetupLayout.h"
#include "SetupText.h"

static void SetupTextMP( const char *text, float x, float y, float width, const idVec4 &color, int face, float scale,
						 int align, float upper, float lower, bool caption = false );

static void SetupPictureMP( const char *name, const idVec4 &rect, const idVec4 &color ) {
	if ( !*name ) {
		return;
	}
	const idMaterial *image = declManager->FindMaterial( name, false );
	if ( image ) {
		renderSystem->SetColor( color );
		renderSystem->DrawStretchPic( rect.x, rect.y, rect.z, rect.w, 0, 0, 1, 1, image );
	}
}

static void SetupScrollPaintMP( const jkx::playerSetupMP_t &setup, const idVec4 &rect, const jkx::forceMenu_t &menu ) {
	const bool				   academy = menu.academy;
	const jkx::setupScrollMP_t scroll  = setup.Scroll( academy, rect );
	const int				   pointer = academy ? int( menu.mouseY - rect.y ) : int( menu.mouseX - rect.x );
	const int				   thumb   = scroll.DrawThumb( pointer, setup.dragging && !setup.repeat.step );
	if ( academy ) {
		// FEEDER_Q3HEADS shifts the vertical art two pixels left. Its authored
		// hit rectangles still start at the outer 16 units of the list.
		const float x = rect.x + rect.z - 19;
		SetupPictureMP( "jk3/saber_menu/scrollbar_arrow_up_a", idVec4( x, rect.y + 1, 16, 16 ), colorWhite );
		SetupPictureMP( "jk3/saber_menu/scrollbar", idVec4( x, rect.y + 16, 16, rect.w - 31 ), colorWhite );
		SetupPictureMP( "jk3/saber_menu/scrollbar_arrow_dwn_a", idVec4( x, rect.y + rect.w - 17, 16, 16 ), colorWhite );
		SetupPictureMP( "jk3/saber_menu/scrollbar_thumb", idVec4( x, rect.y + thumb, 16, 16 ), colorWhite );
	} else {
		const float y = rect.y + rect.w - 17;
		SetupPictureMP( "jk2/player_setup/scrollbar_arrow_left", idVec4( rect.x + 1, y, 16, 16 ), colorWhite );
		SetupPictureMP( "jk2/player_setup/scrollbar", idVec4( rect.x + 16, y, rect.z - 31, 16 ), colorWhite );
		SetupPictureMP( "jk2/player_setup/scrollbar_arrow_right", idVec4( rect.x + rect.z - 17, y, 16, 16 ),
						colorWhite );
		SetupPictureMP( "jk2/player_setup/scrollbar_thumb", idVec4( rect.x + thumb, y, 16, 16 ), colorWhite );
	}
}

static void SetupHeadsPaintMP( const jkx::playerSetupMP_t &setup, const idVec4 &rect, const jkx::forceMenu_t &menu,
							   bool focus ) {
	const idVec4 border = focus ? colorRed : setup.page->GetVec4( "headlist_bordercolor", ".5 .5 .5 1" );
	ForcePanelMP( rect.x, rect.y, rect.z, rect.w, border );
	ForcePanelMP( rect.x + 1, rect.y + 1, rect.z - 2, rect.w - 2, colorBlack );
	SetupScrollPaintMP( setup, rect, menu );
	for ( int i = 0; i < ( menu.academy ? 18 : 6 ) && setup.first + i < setup.heads.Num( ); ++i ) {
		const float x		 = rect.x + ( i % 6 ) * 64;
		const float y		 = rect.y + ( i / 6 ) * 64;
		const bool	selected = setup.first + i == setup.selected;
		if ( selected ) {
			ForcePanelMP( x + 1, y + 1, 63, 63, border );
		}
		SetupPictureMP( setup.Head( setup.first + i, true ), idVec4( x + 2, y + 2, 62, 62 ), colorWhite );
	}
}

static void SetupBorderMP( const idVec4 &rect, float width, const idVec4 &color ) {
	// WINDOW_STYLE_EMPTY still paints WINDOW_BORDER_FULL. The Academy
	// model, Force and saber frames have no fill behind the outline.
	if ( width <= 0 || color.w <= 0 || rect.z < 2 * width || rect.w < 2 * width ) {
		return;
	}
	ForcePanelMP( rect.x, rect.y, rect.z, width, color );
	ForcePanelMP( rect.x, rect.y + rect.w - width, rect.z, width, color );
	ForcePanelMP( rect.x, rect.y + width, width, rect.w - 2 * width, color );
	ForcePanelMP( rect.x + rect.z - width, rect.y + width, width, rect.w - 2 * width, color );
}

static void DrawPlayerSetupMP( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu ) {
	const idDict &page	= *setup.page;
	const int	  focus = menu.pointer ? setup.hover : setup.focus;
	const bool	  colorFocus = !menu.academy && !setup.Key( focus ).Icmp( "effectfield" );
	const idVec4  panel = page.GetVec4( "rect" );
	const int	  count = page.GetInt( "count" );
	const int	  interval	 = page.GetInt( "appearanceincrement" );
	const idVec4  pulse = page.GetVec4( "focuscolor", "1 1 1 1" ) * jkx::MenuFocusPulse( gameLocal.realClientTime );
	for ( int i = 0; i < count; ++i ) {
		const idStr item = setup.Key( i );
		if ( !setup.appearance.Paint( page.GetInt( item + "_appearance_slot" ), gameLocal.realClientTime, interval ) ||
			 !setup.Visible( menu, item ) ) {
			continue;
		}
		const idVec4 rect = setup.Rect( item );
		const bool	 highlight = i == focus || ( colorFocus && !item.Icmp( "effectentry" ) );
		const bool	 enabled   = setup.Enabled( menu, item );
		idVec4		 fore	   = !enabled	 ? page.GetVec4( "disablecolor", ".5 .5 .5 1" )
								 : highlight ? colorWhite
											 : page.GetVec4( item + "_forecolor", "1 1 1 1" );
		const idVec4 back = page.GetVec4( item + "_backcolor", "0 0 0 0" );
		const idStr	 name = page.GetString( item + "_name" );
		if ( !name.Icmp( "headlist" ) ) {
			SetupHeadsPaintMP( setup, rect, menu, i == focus );
			continue;
		}
		if ( !name.Icmp( "effectfield" ) || !name.Icmp( "effectfield2" ) ) {
			int color = idMath::ClampInt( 0, 5, cvarSystem->GetCVarInteger( "color1" ) );
			if ( menu.teams && !gameLocal.GetLocalPlayer( )->spectating ) {
				color = gameLocal.GetLocalPlayer( )->team == TEAM_MARINE ? 0 : 4;
			}
			SetupPictureMP( page.GetString( va( "saber%d", color ) ), rect, fore );
			continue;
		}
		if ( back.w > 0 ) {
			ForcePanelMP( rect.x, rect.y, rect.z, rect.w, back );
		}
		const bool icon = !name.Icmp( "saber" ) || !name.Icmp( "configforcebutton" ) || !name.Icmp( "custom" );
		SetupPictureMP( page.GetString( item + "_background" ), rect, icon ? fore : colorWhite );
		if ( page.GetInt( item + "_border" ) == 1 ) {
			SetupBorderMP( rect, page.GetFloat( item + "_bordersize", "1" ), page.GetVec4( item + "_bordercolor" ) );
		}
		const char *label = page.GetString( item + "_text" );
		if ( !*label ) {
			continue;
		}
		// Moving into a gap clears hover but leaves keyboard focus on its item.
		if ( enabled && i == setup.focus ) {
			fore = pulse;
		}
		idStr		text  = common->GetLocalizedString( label );
		const idStr owner = page.GetString( item + "_ownerdraw" );
		if ( !name.Icmp( "namefield" ) ) {
			text += " ";
			idStr value = setup.name.value;
			if ( setup.name.editing && ( ( gameLocal.time / 500 ) & 1 ) == 0 ) {
				value.Insert( setup.name.overstrike ? '_' : '|', setup.name.cursor );
			}
			text += value;
		} else if ( !owner.Icmp( "UI_FORCE_RANK" ) ) {
			text += " ";
			text += MatchLabelMP( va( "MASTERY%d", menu.rank ), va( "%d", menu.rank ) );
		} else if ( !owner.Icmp( "UI_FORCE_SIDE" ) ) {
			text += " ";
			text += jkxClassicMatchHud::ForceLabelMP( menu.academy, menu.powers.side == 1 ? 23 : 24 );
		} else if ( !owner.Icmp( "UI_FORCE_POINTS" ) ) {
			text += va( " %d", menu.Remaining( ) );
		} else if ( !owner.Icmp( "UI_JEDI_NONJEDI" ) ) {
			text += " ";
			text += jkxClassicMatchHud::ForceLabelMP( menu.academy, menu.jedi ? 27 : 28 );
		} else if ( !owner.Icmp( "UI_SKIN_COLOR" ) ) {
			text += " ";
			const char *fallback = setup.skin == 1 ? "#str_981139" : setup.skin == 2 ? "#str_981140" : "#str_234004";
			text += common->GetLocalizedString( page.GetString( va( "skin%d", setup.skin ), fallback ) );
		}
		const int	align  = page.GetInt( item + "_textalign" );
		const float x	   = rect.x + page.GetFloat( item + "_textalignx" );
		const float y	   = rect.y + page.GetFloat( item + "_textaligny" );
		float		width  = rect.z > 0 ? rect.z : align == 1 ? panel.z - 20 : panel.x + panel.z - x;
		float		bottom = rect.y + ( rect.w > 0 ? rect.w : 24.f );
		if ( !name.Icmp( "setcolor" ) ) {
			bottom = setup.Rect( "headlist" ).y - 1;
		} else if ( !menu.academy && !name.Icmp( "modeltitle" ) ) {
			width = setup.Rect( "setcolor" ).x - x - 4;
		} else if ( menu.academy && menu.chooseJedi && !name.Icmp( "setpoints" ) ) {
			width = setup.Rect( "jedinonjedi" ).x - x - 4;
		}
		const int	face   = page.GetInt( item + "_font", "2" );
		const float scale  = page.GetFloat( item + "_textscale", "1" );
		const char *second = page.GetString( item + "_text2" );
		const float y2	   = rect.y + page.GetFloat( item + "_text2aligny" );
		SetupTextMP( text, x, y, width, fore, face, scale, align, y, *second ? y2 : bottom );
		if ( *second ) {
			SetupTextMP( common->GetLocalizedString( second ), x, y2, width, fore, face, scale, align, y2, bottom );
		}
	}
	if ( focus >= 0 ) {
		const char *desc = page.GetString( setup.Key( focus ) + "_desc" );
		if ( *desc ) {
			const float x	  = page.GetFloat( "descx" );
			const float y	  = page.GetFloat( "descy" );
			const float width = 2 * Min( x - 4, SCREEN_WIDTH - x - 4 );
			// Outcast puts help below the action row. Academy puts it in
			// the strip between the lower panel and the row's first label.
			const idVec4 box   = setup.Rect( "background_4" );
			const float	 upper = menu.academy ? box.y + box.w : y;
			const float	 lower = menu.academy
									 ? setup.Rect( "applycurrent" ).y + page.GetFloat( "applycurrent_textaligny" ) - 1
									 : panel.y + panel.w;
			SetupTextMP( common->GetLocalizedString( desc ), x, y, width, page.GetVec4( "desccolor", "1 1 1 1" ),
						 menu.academy ? 4 : 2, page.GetFloat( "descscale", "1" ), page.GetInt( "descalignment", "1" ),
						 upper, lower, true );
		}
	}
	if ( menu.pointer ) {
		ForcePanelMP( menu.mouseX - 2, menu.mouseY - 2, 4, 4, colorWhite );
	}
	renderSystem->SetColor( colorWhite );
}
