// Copyright (C) 2026 JKX
#include "../../hud/MenuPaint.h"
#include "../SetupLayout.h"

// A single-stage portrait can use its image directly. Animated controls,
// tint choices and UI_EFFECTS need the complete material.
static idStr SetupPictureMP( const char *name ) {
	if ( !*name || !idStr::Cmp( name, "_white" ) ) {
		return "";
	}
	const idMaterial *image = declManager->FindMaterial( name, false );
	if ( !image || image->GetState( ) == DS_DEFAULTED ) {
		return "";
	}
	if ( image->GetNumStages( ) > 1 ) {
		return va( "q4-decl/%s", name );
	}
	const char *texture = image->ImageName( );
	return texture && *texture && idStr::Icmp( texture, "_scratch" ) ? texture : "";
}

static void SetupListBar( const jkx::playerSetupMP_t &setup, const char *role, int thumb, int first, int count,
						  int selected, bool focused ) {
	const idStr list = idStr( role ) + "_";
	setup.document->SetStateBool( list + "visible", true );
	setup.document->SetStateInt( list + "thumb", thumb );
	setup.document->SetStateInt( list + "count", count );
	setup.document->SetStateInt( list + "selected", selected - first );
	setup.document->SetStateBool( list + "focused", focused );
}

#include "../../jk3/hud/CharacterMenu.inl"

static void SetupHeadsPaintMP( const jkx::playerSetupMP_t &setup, const idVec4 &rect, const jkx::forceMenu_t &menu,
							   bool focus ) {
	const bool				   academy = menu.academy;
	const jkx::setupScrollMP_t scroll  = setup.Scroll( academy, rect );
	const int				   pointer = academy ? int( menu.mouseY - rect.y ) : int( menu.mouseX - rect.x );
	const int				   thumb   = scroll.DrawThumb( pointer, setup.dragging && !setup.repeat.step );
	const int				   count   = idMath::ClampInt( 0, academy ? 18 : 6, setup.heads.Num( ) - setup.first );
	const char				  *role	   = academy ? "heads3" : "heads2";
	SetupListBar( setup, role, thumb, setup.first, count, setup.selected, focus );
	for ( int i = 0; i < count; ++i ) {
		const idStr source = SetupPictureMP( setup.Head( setup.first + i, true ) );
		setup.document->SetStateString( va( "%s_icon%d", role, i ), source );
	}
}

static idStr SetupEffectMP( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu ) {
	int color = idMath::ClampInt( 0, 5, cvarSystem->GetCVarInteger( "color1" ) );
	if ( menu.teams && !gameLocal.GetLocalPlayer( )->spectating ) {
		color = gameLocal.GetLocalPlayer( )->team == TEAM_MARINE ? 0 : 4;
	}
	return SetupPictureMP( setup.page->GetString( va( "saber%d", color ) ) );
}

static void SetupLabelMP( const jkx::playerSetupMP_t &setup, const jkx::forceMenu_t &menu, const idStr &item,
						  idVec4 fore, bool focused, retainedLabels_t &labels, int index ) {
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
		const jkx::nameFieldMP_t &field = setup.name;
		PaintEditField( labels, field.value, field.cursor, focused && field.editing, field.overstrike,
						field.paintOffset, field.maxPaintChars, text, x, y, width, bottom, fore, face, scale,
						menu.academy );
		return;
	}
	const char *second = page.GetString( item + "_text2" );
	const float y2	   = rect.y + page.GetFloat( item + "_text2aligny" );
	labels( va( "item%d", index ), text, x, y, width, fore, face, scale, align, y, *second ? y2 : bottom );
	if ( *second ) {
		labels( va( "second%d", index ), common->GetLocalizedString( second ), x, y2, width, fore, face, scale, align,
				y2, bottom );
	}
}

#include "../../common/hud/PlayerSetup.inl"
