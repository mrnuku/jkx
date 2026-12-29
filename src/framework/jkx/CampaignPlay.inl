// Copyright (C) 2026 JKX
// Retail UI_MapCountByGameType and the server browser each saw one
// title's data. In the unified session the explicit MP home supplies it.
static int Session_ClassicArenaTitle( ) {
	const jkx::home_t home = jkx::PreferredHome( );
	return home.multiplayer && !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) &&
				   !idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" )
			   ? home.title
			   : 0;
}

static void Session_PublishOutcastLogo( idUserInterface *page ) {
	const idDeclEntityDef *controls = static_cast<const idDeclEntityDef *>(
		declManager->FindType( DECL_ENTITYDEF, "jk2/hud/controls_sp", false, true ) );
	if ( controls ) {
		page->SetStateString( "jk.logo", controls->dict.GetString( "logo_model" ) );
		float xyz[ 3 ] = { };
		if ( sscanf( controls->dict.GetString( "logo_origin" ), "%f %f %f", &xyz[ 0 ], &xyz[ 1 ], &xyz[ 2 ] ) == 3 ) {
			for ( int i = 0; i < 3; ++i ) {
				page->SetStateFloat( va( "jk.logo%c", "XYZ"[ i ] ), xyz[ i ] );
			}
		}
	}
}

static void Session_PublishClassicPlay( idUserInterface *page ) {
	const bool jk = !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) &&
					!idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" );
	page->SetStateBool( "play.classic", false );
	if ( jk ) {
		const jkx::home_t home = jkx::InstalledHomes( ).ForMode( jkx::PreferredHome( ), true );
		if ( !home.title ) {
			return;
		}
		const bool academy	= home.title == 3;
		const int  bank		= academy ? 91211200 : 90071200;
		bool	   complete = true;
		for ( int i = 0; i < ( academy ? 36 : 24 ); ++i ) {
			const idStr token = va( "#str_%d", i < 24 ? bank + i : 91211300 + i - 24 );
			const idStr value = common->GetLanguageDict( )->GetString( token );
			if ( value.IsEmpty( ) || value == token ) {
				complete = false;
				break;
			}
			page->SetStateString( va( "play.label%d", i ), value.c_str( ) );
		}
		// Keep the Solo bank stable for existing imports.
		for ( int i = 0; i < 3; ++i ) {
			const idStr token = va( "#str_%d", bank + 24 + i );
			const idStr label = common->GetLanguageDict( )->GetString( token );
			page->SetStateString( va( "play.label%d", 36 + i ), label == token ? "" : label.c_str( ) );
		}
		page->SetStateBool( "play.classic", complete );
		page->SetStateBool( "play.academy", academy );
		page->SetStateInt( "play.page", -1 );
		if ( !academy ) {
			Session_PublishOutcastLogo( page );
		}
	}
}

static void Session_ResetClassicPlay( idUserInterface *page ) {
	if ( page->State( ).GetBool( "play.classic" ) ) {
		// A fresh launch enters main.menu. Sibling pages and server
		// browsers return directly to multiplayer.menu instead.
		page->SetStateInt( "play.page", -2 );
		page->SetStateBool( "play.extended", false );
		page->SetStateBool( "play.leaving", false );
		page->SetStateInt( "jk.stage", 0 );
	}
}
