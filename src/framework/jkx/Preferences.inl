// Copyright (C) 2026 JKX
static const char *MainMenuCrosshairPrefix( const idDict &dict ) {
	return dict.FindKey( "crosshair_0" ) ? "crosshair_" : "mtr_crosshair";
}

static const idDict *Session_ClassicCrosshairs( ) {
	if ( !idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" ) ) {
		const idDeclEntityDef *choices = static_cast<const idDeclEntityDef *>(
			declManager->FindType( DECL_ENTITYDEF, "jk2_crosshairs", false, true ) );
		if ( choices && choices->dict.FindKey( "crosshair_0" ) ) {
			return &choices->dict;
		}
	}
	return NULL;
}

#ifndef ID_DEDICATED
static void Session_SetupDisplay( idUserInterface *child, idUserInterface *parent ) {
	const int campaign = parent ? parent->State( ).GetInt( "jk.setup" ) : 0;
	child->SetStateInt( "jk.setup", campaign );
	child->SetStateBool( "jk.more", campaign && parent->State( ).GetBool( "jk.more" ) );
}

static void Session_ReturnDisplay( idUserInterface *parent ) {
	const int campaign = parent->State( ).GetInt( "jk.setup" );
	if ( campaign == 2 || campaign == 3 ) {
		Session_CampaignVideo( parent, campaign == 3, 0 );
	}
}

static void Session_ResetBindings( idUserInterface *gui ) {
	gui->SetStateBool( "jk.arena", false );
	gui->SetStateInt( "jk.fadeGroup", -1 );
	gui->SetStateFloat( "jk.bindAlpha", 0.0f );
	gui->SetStateInt( "jk.bindTitle", 0 );
	gui->SetStateInt( "jk.deviceTitle", 0 );
}
#endif

static bool Session_ClassicMixer( idUserInterface *parent ) {
	return parent->State( ).GetBool( "jk.mix" );
}
