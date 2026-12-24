#include "../SetupLayout.h"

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

static void SetupHeadsPaintMP( const jkx::playerSetupMP_t &setup, const idVec4 &rect, bool academy, bool focus ) {
	const idVec4 border = focus ? colorRed : idVec4( .5f, .5f, .5f, 1 );
	ForcePanelMP( rect.x, rect.y, rect.z, rect.w, border );
	ForcePanelMP( rect.x + 1, rect.y + 1, rect.z - 2, rect.w - 2, colorBlack );
	for ( int i = 0; i < ( academy ? 18 : 6 ) && setup.first + i < setup.heads.Num( ); ++i ) {
		const float x = rect.x + ( i % 6 ) * 64;
		const float y = rect.y + ( i / 6 ) * 64;
		if ( setup.first + i == setup.selected ) {
			ForcePanelMP( x, y, 64, 64, colorWhite );
		}
		SetupPictureMP( setup.Head( setup.first + i, true ), idVec4( x + 2, y + 2, 60, 60 ), colorWhite );
	}
}

static void DrawPlayerSetupMP( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu ) {
	const idDict &page	= *setup.page;
	const int	  focus = menu.pointer ? setup.hover : setup.focus;
	const idVec4  panel = page.GetVec4( "rect" );
	const int	  count = page.GetInt( "count" );
	for ( int i = 0; i < count; ++i ) {
		const idStr item = setup.Key( i );
		if ( !setup.Visible( menu, item ) ) {
			continue;
		}
		const idVec4 rect = setup.Rect( item );
		const idVec4 fore = i == focus ? colorWhite : page.GetVec4( item + "_forecolor", "1 1 1 1" );
		const idVec4 back = page.GetVec4( item + "_backcolor", "0 0 0 0" );
		const idStr	 name = page.GetString( item + "_name" );
		if ( !name.Icmp( "headlist" ) ) {
			SetupHeadsPaintMP( setup, rect, menu.academy, i == focus );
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
		const char *label = page.GetString( item + "_text" );
		if ( !*label ) {
			continue;
		}
		idStr		text  = common->GetLocalizedString( label );
		const idStr owner = page.GetString( item + "_ownerdraw" );
		if ( !name.Icmp( "namefield" ) ) {
			text += " ";
			text += cvarSystem->GetCVarString( "ui_name" );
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
		const int	align = page.GetInt( item + "_textalign" );
		const float x	  = rect.x + page.GetFloat( item + "_textalignx" );
		const float y	  = rect.y + page.GetFloat( item + "_textaligny" );
		const float width = rect.z > 0 ? rect.z : align == 1 ? panel.z - 20 : panel.x + panel.z - x;
		const float scale = page.GetFloat( item + "_textscale", "1" );
		jkxClassicMatchHud::Text( text, x, y, width, fore, 1.2f * scale, align == 2, align == 0, false, false, true );
		const char *second = page.GetString( item + "_text2" );
		if ( *second ) {
			jkxClassicMatchHud::Text( common->GetLocalizedString( second ), x,
									  rect.y + page.GetFloat( item + "_text2aligny" ), width, fore, 1.2f * scale,
									  align == 2, align == 0, false, false, true );
		}
	}
	if ( focus >= 0 ) {
		const char *desc = page.GetString( setup.Key( focus ) + "_desc" );
		if ( *desc ) {
			jkxClassicMatchHud::Proportional(
				common->GetLocalizedString( desc ), page.GetFloat( "descx" ), page.GetFloat( "descy" ), panel.z - 16,
				page.GetVec4( "desccolor", "1 1 1 1" ), page.GetFloat( "descscale", "1" ), true );
		}
	}
	if ( menu.pointer ) {
		ForcePanelMP( menu.mouseX - 2, menu.mouseY - 2, 4, 4, colorWhite );
	}
	renderSystem->SetColor( colorWhite );
}
