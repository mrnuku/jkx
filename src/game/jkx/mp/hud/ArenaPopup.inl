// Copyright (C) 2026 JKX
#include "../../hud/ControlTypeface.h"

static idUserInterface *popupDocument;

static bool PrepareArenaPopupMP( bool bot, bool highlight ) {
	if ( !popupDocument ) {
		popupDocument = uiManager->FindGui( "guis/hud/arena_popup.rui", true, true );
		if ( !popupDocument ) {
			return false;
		}
		const bool		  academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
		const idMaterial *panel =
			declManager->FindMaterial( academy ? "jk3/hud/menu_box_ingame" : "jk2/hud/menu_box_ingame" );
		popupDocument->SetStateString( "panel", panel->ImageName( ) );
		popupDocument->SetStateBool( "academy", academy );
		popupDocument->SetStateBool( "bot", bot );
		popupDocument->SetStateBool( "voice", !bot );
	}
	popupDocument->SetStateBool( "okButton", bot && highlight );
	popupDocument->SetStateBool( "voiceGroup", !bot && voicePage != 0 );
	popupDocument->SetStateInt( "selection", voiceSelection );
	popupDocument->SetStateFloat( "pulse", jkx::MenuFocusPulse( gameLocal.realClientTime ) );
	return true;
}

struct popupCaptionsMP_t {
	const controlTypeface_t type{ true };
	const float				scale = idMath::ClampFloat( .5f, 2.f, cvarSystem->GetCVarFloat( "ui_hudScale" ) );

	void Bind( const char *role, const char *text, float width, float size ) const {
		popupDocument->SetStateString( role, text );
		popupDocument->SetStateFloat( va( "%s.size", role ), type.Fit( text, width, scale * size ) );
	}
};

static void DrawArenaPopupMP( bool academy ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );
	popupDocument->StateChanged( gameLocal.realClientTime );
	popupDocument->Redraw( gameLocal.realClientTime );
	renderSystem->SetColor( colorWhite );
	if ( voicePointer ) {
		jkx::DrawMenuCursor( academy, true, voiceMouseX, voiceMouseY );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
