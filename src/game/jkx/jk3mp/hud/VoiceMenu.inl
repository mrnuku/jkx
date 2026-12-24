// The Academy chat page and the Outcast response head are distinct menus.
static idCVar ui_voiceMenu( "ui_voiceMenu", "0", CVAR_GAME | CVAR_ROM | CVAR_BOOL,
							"Academy team voice menu captures local input" );
static bool	  siegePicking;
static int	  voicePage;
static int	  voiceSelection;
static int	  voiceMouseX;
static int	  voiceMouseY;
static bool	  voicePointer;

static void CloseVoiceJK3MP( ) {
	if ( ui_voiceMenu.GetBool( ) ) {
		ui_voiceMenu.SetBool( false );
		siegePicking = false;
		if ( usercmdGen ) {
			usercmdGen->InhibitUsercmd( INHIBIT_VOICE_MENU, false );
		}
	}
}

#include "SiegeMenu.inl"

static const idDict *VoiceMenuJK3MP( ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !gameLocal.IsTeamGame( ) ||
		 !gameLocal.GetLocalPlayer( ) || gameLocal.GetDemoState( ) != DEMO_NONE || gameLocal.isRepeater ||
		 jkx::CurrentForceMenuMP( ) ) {
		return NULL;
	}
	return gameLocal.FindEntityDefDict( "jk3/hud/voicechat", false );
}

static void Cmd_VoiceChatJK3MP( const idCmdArgs &args ) {
	if ( !usercmdGen || siegePicking || !VoiceMenuJK3MP( ) ) {
		return;
	}
	voicePage	   = 0;
	voiceSelection = 0;
	voiceMouseX	   = 100;
	voiceMouseY	   = 155;
	voicePointer   = false;
	ui_voiceMenu.SetBool( true );
	usercmdGen->InhibitUsercmd( INHIBIT_VOICE_MENU, true );
}

static void Cmd_VoiceInputJK3MP( const idCmdArgs &args ) {
	if ( !ui_voiceMenu.GetBool( ) ) {
		return;
	}
	if ( siegePicking && idStr::Icmp( args.Argv( 1 ), "move" ) ) {
		SiegeInputJK3MP( atoi( args.Argv( 2 ) ) );
		return;
	}
	const idDict *menu = siegePicking ? SiegePageJK3MP( ) : VoiceMenuJK3MP( );
	if ( !menu ) {
		CloseVoiceJK3MP( );
		return;
	}
	if ( !idStr::Icmp( args.Argv( 1 ), "move" ) ) {
		voicePointer = true;
		voiceMouseX	 = idMath::ClampInt( 0, 639, voiceMouseX + idMath::ClampInt( -640, 640, atoi( args.Argv( 2 ) ) ) );
		voiceMouseY	 = idMath::ClampInt( 0, 479, voiceMouseY + idMath::ClampInt( -480, 480, atoi( args.Argv( 3 ) ) ) );
		voiceSelection = jkx::VoiceHitJK3MP( voicePage, voiceMouseX, voiceMouseY );
		return;
	}
	const int  key	 = atoi( args.Argv( 2 ) );
	const int  count = jkx::VoiceRowsJK3MP( voicePage );
	const bool up	 = key == K_UPARROW || key == K_JOY9 || key == K_MWHEELUP;
	const bool down	 = key == K_DOWNARROW || key == K_JOY10 || key == K_MWHEELDOWN;
	if ( up || down ) {
		voicePointer = false;
		voiceSelection =
			up ? ( voiceSelection <= 0 ? count : voiceSelection - 1 ) : ( voiceSelection + 1 ) % ( count + 1 );
		return;
	}
	int choice = voiceSelection;
	if ( key >= '1' && key <= '6' ) {
		choice = key - '1';
		if ( choice >= count ) {
			return;
		}
	} else if ( key == K_JOY4 || key == K_MOUSE2 || key == K_BACKSPACE ) {
		CloseVoiceJK3MP( );
		return;
	} else if ( key != K_ENTER && key != K_KP_ENTER && key != K_MOUSE1 && key != K_JOY3 ) {
		return;
	}
	if ( choice == count || choice < 0 ) {
		CloseVoiceJK3MP( );
	} else if ( !voicePage ) {
		voicePage	   = choice + 1;
		voiceSelection = 0;
		voicePointer   = false;
	} else {
		const char *token = menu->GetString( va( "command%d", jkx::VoiceTitleJK3MP( voicePage ) + choice + 1 ) );
		CloseVoiceJK3MP( );
		// Pass a single argument through the same whitelist as a typed voice_cmd.
		idCmdArgs command;
		command.AppendArg( "voice_cmd" );
		command.AppendArg( token );
		idMultiplayerGame::VoiceChat_f( command );
	}
}

static const char *VoiceLabelJK3MP( const idDict &menu, int index ) {
	return common->GetLocalizedString( menu.GetString( va( "label%d", index ) ) );
}

static void DrawVoiceMenuJK3MP( const idDict &menu ) {
	const int	 title = jkx::VoiceTitleJK3MP( voicePage );
	const int	 count = jkx::VoiceRowsJK3MP( voicePage );
	const idVec4 blue( .549f, .854f, 1, 1 );
	const idVec4 gold( 1, .682f, 0, 1 );
	const bool	 viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor( colorWhite );
	renderSystem->DrawStretchPic( 10, 100, 180, 260, 0, 0, 1, 1,
								  declManager->FindMaterial( "jk3/hud/menu_box_ingame" ) );
	renderSystem->DrawStretchPic( 10, 105, 180, voicePage ? 48 : 26, 0, 0, 1, 1,
								  declManager->FindMaterial( "jk3/hud/menu_blendbox" ) );
	jkxClassicMatchHud::Text( VoiceLabelJK3MP( menu, 0 ), 100, 117, 176, blue, 1.2f );
	if ( voicePage ) {
		jkxClassicMatchHud::Text( VoiceLabelJK3MP( menu, title ), 100, 137, 176, blue, 1.2f );
	}
	for ( int i = 0; i <= count; ++i ) {
		const bool	cancel = i == count;
		const float y	   = cancel ? 343 : ( voicePage ? 167 : 153 ) + i * 30;
		jkxClassicMatchHud::Text( VoiceLabelJK3MP( menu, cancel ? 7 : title + 1 + i ), cancel ? 100 : 24, y, 156,
								  i == voiceSelection ? colorWhite : gold, 1.33f, false, !cancel );
	}
	if ( voicePointer ) {
		renderSystem->SetColor( colorWhite );
		renderSystem->DrawStretchPic( voiceMouseX - 2, voiceMouseY - 2, 4, 4, 0, 0, 1, 1,
									  declManager->FindMaterial( "_white" ) );
	}
	renderSystem->SetUseUIViewportFor2D( viewport );
}
