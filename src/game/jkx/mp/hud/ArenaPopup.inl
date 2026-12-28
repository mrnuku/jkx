// Copyright (C) 2026 JKX
static idUserInterface *popupDocument;

static void DrawArenaPopupMP( bool bot, bool highlight ) {
	if ( !popupDocument ) {
		popupDocument = uiManager->FindGui( "guis/hud/arena_popup.rui", true, true );
		if ( !popupDocument ) {
			return;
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
	popupDocument->StateChanged( gameLocal.realClientTime );
	popupDocument->Redraw( gameLocal.realClientTime );
	renderSystem->SetColor( colorWhite );
}
