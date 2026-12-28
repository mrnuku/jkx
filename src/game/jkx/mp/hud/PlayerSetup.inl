// Copyright (C) 2026 JKX
#include "../../hud/MenuPaint.h"
#include "../SetupLayout.h"

static void SetupTextMP( const char *text, float x, float y, float width, const idVec4 &color, int face, float scale,
						 int align, float upper, float lower, bool caption = false );
static void SetupNameMP( const jkx::nameFieldMP_t &name, const char *label, float x, float y, float width, float bottom,
						 const idVec4 &color, int face, float scale, bool focused, bool academy );

// ingame_player paints the list cells and frames in item order. Bind
// that sequence once, then overlay the original proportional font atlas.
static void SetupPictureMP( const jkx::playerSetupMP_t &setup, const char *name, const idVec4 &rect,
							const idVec4 &color ) {
	if ( !*name || rect.z <= 0 || rect.w <= 0 ) {
		return;
	}
	const idMaterial *image = declManager->FindMaterial( name, false );
	if ( !image || image->GetState( ) == DS_DEFAULTED ) {
		return;
	}
	if ( !setup.document ) {
		renderSystem->SetColor( color );
		renderSystem->DrawStretchPic( rect.x, rect.y, rect.z, rect.w, 0, 0, 1, 1, image );
		return;
	}
	const char *texture = image->ImageName( );
	if ( !texture || !*texture || !idStr::Icmp( texture, "_scratch" ) ) {
		return;
	}
	if ( setup.layers >= 64 ) {
		if ( setup.layers == 64 ) {
			gameLocal.Warning( "Player setup exceeded 64 retained layers" );
		}
		setup.layers++;
		return;
	}
	const idStr slot = va( "layer%d_", setup.layers++ );
	// Animated frames must keep all material stages when submitted in
	// the retained item order. Raw portraits still use the image wrapper.
	setup.document->SetStateString( slot + "image", image->GetNumStages( ) > 1 ? va( "q4-decl/%s", name ) : texture );
	setup.document->SetStateBool( slot + "visible", true );
	const char *const axes[]	 = { "x", "y", "w", "h" };
	const char *const channels[] = { "r", "g", "b", "a" };
	for ( int i = 0; i < 4; ++i ) {
		setup.document->SetStateFloat( slot + axes[ i ], rect[ i ] );
		setup.document->SetStateFloat( slot + channels[ i ], color[ i ] );
	}
}

static void SetupPanelMP( const jkx::playerSetupMP_t &setup, float x, float y, float width, float height,
						  const idVec4 &color ) {
	SetupPictureMP( setup, "_white", idVec4( x, y, width, height ), color );
}

#include "../../jk3/hud/CharacterMenu.inl"

static void SetupScrollPaintMP( const jkx::playerSetupMP_t &setup, const idVec4 &rect, const jkx::forceMenu_t &menu ) {
	const bool				   academy = menu.academy;
	const jkx::setupScrollMP_t scroll  = setup.Scroll( academy, rect );
	const int				   pointer = academy ? int( menu.mouseY - rect.y ) : int( menu.mouseX - rect.x );
	const int				   thumb   = scroll.DrawThumb( pointer, setup.dragging && !setup.repeat.step );
	if ( academy ) {
		// FEEDER_Q3HEADS shifts the vertical art two pixels left. Its authored
		// hit rectangles still start at the outer 16 units of the list.
		const float x = rect.x + rect.z - 19;
		SetupPictureMP( setup, "jk3/saber_menu/scrollbar_arrow_up_a", idVec4( x, rect.y + 1, 16, 16 ), colorWhite );
		SetupPictureMP( setup, "jk3/saber_menu/scrollbar", idVec4( x, rect.y + 16, 16, rect.w - 31 ), colorWhite );
		SetupPictureMP( setup, "jk3/saber_menu/scrollbar_arrow_dwn_a", idVec4( x, rect.y + rect.w - 17, 16, 16 ),
						colorWhite );
		SetupPictureMP( setup, "jk3/saber_menu/scrollbar_thumb", idVec4( x, rect.y + thumb, 16, 16 ), colorWhite );
	} else {
		const float y = rect.y + rect.w - 17;
		SetupPictureMP( setup, "jk2/player_setup/scrollbar_arrow_left", idVec4( rect.x + 1, y, 16, 16 ), colorWhite );
		SetupPictureMP( setup, "jk2/player_setup/scrollbar", idVec4( rect.x + 16, y, rect.z - 31, 16 ), colorWhite );
		SetupPictureMP( setup, "jk2/player_setup/scrollbar_arrow_right", idVec4( rect.x + rect.z - 17, y, 16, 16 ),
						colorWhite );
		SetupPictureMP( setup, "jk2/player_setup/scrollbar_thumb", idVec4( rect.x + thumb, y, 16, 16 ), colorWhite );
	}
}

static void SetupHeadsPaintMP( const jkx::playerSetupMP_t &setup, const idVec4 &rect, const jkx::forceMenu_t &menu,
							   bool focus ) {
	const idVec4 border = focus ? colorRed : setup.page->GetVec4( "headlist_bordercolor", ".5 .5 .5 1" );
	SetupPanelMP( setup, rect.x, rect.y, rect.z, rect.w, border );
	SetupPanelMP( setup, rect.x + 1, rect.y + 1, rect.z - 2, rect.w - 2, colorBlack );
	SetupScrollPaintMP( setup, rect, menu );
	for ( int i = 0; i < ( menu.academy ? 18 : 6 ) && setup.first + i < setup.heads.Num( ); ++i ) {
		const float x		 = rect.x + ( i % 6 ) * 64;
		const float y		 = rect.y + ( i / 6 ) * 64;
		const bool	selected = setup.first + i == setup.selected;
		if ( selected ) {
			SetupPanelMP( setup, x + 1, y + 1, 63, 63, border );
		}
		SetupPictureMP( setup, setup.Head( setup.first + i, true ), idVec4( x + 2, y + 2, 62, 62 ), colorWhite );
	}
}

static void SetupBorderMP( const jkx::playerSetupMP_t &setup, const idVec4 &rect, float width, const idVec4 &color ) {
	// WINDOW_STYLE_EMPTY still paints WINDOW_BORDER_FULL. The Academy
	// model, Force and saber frames have no fill behind the outline.
	if ( width <= 0 || color.w <= 0 || rect.z < 2 * width || rect.w < 2 * width ) {
		return;
	}
	SetupPanelMP( setup, rect.x, rect.y, rect.z, width, color );
	SetupPanelMP( setup, rect.x, rect.y + rect.w - width, rect.z, width, color );
	SetupPanelMP( setup, rect.x, rect.y + width, width, rect.w - 2 * width, color );
	SetupPanelMP( setup, rect.x + rect.z - width, rect.y + width, width, rect.w - 2 * width, color );
}

// UI_EFFECTS uses three stages including a screen blend. Sampling only
// the first image in the retained panel would drop both glow layers.
static void SetupEffectMP( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu, const idVec4 &rect,
						   const idVec4 &fore ) {
	int color = idMath::ClampInt( 0, 5, cvarSystem->GetCVarInteger( "color1" ) );
	if ( menu.teams && !gameLocal.GetLocalPlayer( )->spectating ) {
		color = gameLocal.GetLocalPlayer( )->team == TEAM_MARINE ? 0 : 4;
	}
	const idMaterial *image = declManager->FindMaterial( setup.page->GetString( va( "saber%d", color ) ), false );
	if ( image ) {
		renderSystem->SetColor( fore );
		renderSystem->DrawStretchPic( rect.x, rect.y, rect.z, rect.w, 0, 0, 1, 1, image );
	}
}

static void SetupLabelMP( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu, const idStr &item,
						  idVec4 fore, bool focused ) {
	const idDict &page	= *setup.page;
	const idVec4  panel = page.GetVec4( "rect" );
	const idVec4  rect	= setup.Rect( item );
	const idStr	  name	= page.GetString( item + "_name" );
	const idVec4  pulse = page.GetVec4( "focuscolor", "1 1 1 1" ) * jkx::MenuFocusPulse( gameLocal.realClientTime );
	const char	 *label = setup.character.profile && !item.Icmp( "speciesbut" )
							  ? page.GetString( va( "species%d_text", setup.character.species ) )
							  : page.GetString( item + "_text" );
	if ( !*label ) {
		return;
	}
	// Moving into a gap clears hover but leaves keyboard focus on its item.
	if ( focused ) {
		fore = pulse;
	}
	idStr		text  = common->GetLocalizedString( label );
	const idStr owner = page.GetString( item + "_ownerdraw" );
	if ( !owner.Icmp( "UI_FORCE_RANK" ) ) {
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
	const int	face  = page.GetInt( item + "_font", "2" );
	const float scale = page.GetFloat( item + "_textscale", "1" );
	if ( !name.Icmp( "namefield" ) ) {
		SetupNameMP( setup.name, text, x, y, width, bottom, fore, face, scale, focused, menu.academy );
		return;
	}
	const char *second = page.GetString( item + "_text2" );
	const float y2	   = rect.y + page.GetFloat( item + "_text2aligny" );
	SetupTextMP( text, x, y, width, fore, face, scale, align, y, *second ? y2 : bottom );
	if ( *second ) {
		SetupTextMP( common->GetLocalizedString( second ), x, y2, width, fore, face, scale, align, y2, bottom );
	}
}

#include "../../common/hud/PlayerSetup.inl"
