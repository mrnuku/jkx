#include "SiegeMenu.h"

// The Academy chat page and the Outcast response head are distinct menus.
static idCVar					ui_voiceMenu( "ui_voiceMenu", "0", CVAR_GAME | CVAR_ROM | CVAR_BOOL,
											  "Academy team voice menu captures local input" );
static bool						siegePicking;
static jkx::siegeCaptureJK3MP_t siegeCapture;
static int						siegeCapturedFeed = -1;
static bool						botPicking;
static bool						siegeClassShown;
static int						voicePage;
static int						voiceSelection;
static int						voiceMouseX;
static int						voiceMouseY;
static bool						voicePointer;

static idUserInterface *siegeDocument;
#include "../../mp/hud/ArenaPopup.inl"

static void CloseVoiceJK3MP( ) {
	if ( popupDocument ) {
		uiManager->DeAlloc( popupDocument );
		popupDocument = nullptr;
	}
	if ( siegeDocument ) {
		uiManager->DeAlloc( siegeDocument );
		siegeDocument = nullptr;
	}
	if ( ui_voiceMenu.GetBool( ) ) {
		ui_voiceMenu.SetBool( false );
		siegePicking		= false;
		siegeCapture.active = false;
		siegeCapturedFeed	= -1;
		botPicking			= false;
		voicePointer		= false;
		voiceSelection		= -1;
		voicePage			= 0;
		if ( usercmdGen ) {
			usercmdGen->InhibitUsercmd( INHIBIT_VOICE_MENU, false );
		}
	}
}

#include "SiegeMenu.inl"
#include "../../mp/hud/BotMenu.inl"

static const idDict *VoiceMenuJK3MP( ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !gameLocal.IsTeamGame( ) ||
		 !ArenaMenuAvailableMP( ) || jkx::CurrentForceMenuMP( ) ) {
		return NULL;
	}
	return gameLocal.FindEntityDefDict( "jk3/hud/voicechat", false );
}

static void Cmd_VoiceChatJK3MP( const idCmdArgs &args ) {
	if ( ui_voiceMenu.GetBool( ) || !VoiceMenuJK3MP( ) ) {
		return;
	}
	voicePage	   = 0;
	voiceSelection = 0;
	voiceMouseX	   = 100;
	voiceMouseY	   = 155;
	voicePointer   = false;
	ui_voiceMenu.SetBool( true );
	usercmdGen->InhibitUsercmd( INHIBIT_VOICE_MENU, true );
	ArenaMenuSoundMP( "menuroam" );
}

static void Cmd_VoiceInputJK3MP( const idCmdArgs &args ) {
	if ( !ui_voiceMenu.GetBool( ) ) {
		return;
	}
	if ( !idStr::Icmp( args.Argv( 1 ), "release" ) ) {
		siegeCapture.active = false;
		siegeCapturedFeed	= -1;
		return;
	}
	const bool move = !idStr::Icmp( args.Argv( 1 ), "move" );
	if ( !move && idStr::Icmp( args.Argv( 1 ), "key" ) ) {
		return;
	}
	if ( move ) {
		voicePointer = true;
		voiceMouseX	 = jkx::MenuCursor( voiceMouseX, atoi( args.Argv( 2 ) ), 640 );
		voiceMouseY	 = jkx::MenuCursor( voiceMouseY, atoi( args.Argv( 3 ) ), 480 );
	}
	if ( botPicking ) {
		BotInputMP( args, move );
		return;
	}
	if ( siegePicking && !move ) {
		siegeCapture.active = false;
		siegeCapturedFeed	= -1;
		SiegeInputJK3MP( atoi( args.Argv( 2 ) ), atoi( args.Argv( 3 ) ) != 0 );
		return;
	}
	const idDict *menu = siegePicking ? SiegePageJK3MP( ) : VoiceMenuJK3MP( );
	if ( !menu ) {
		CloseVoiceJK3MP( );
		return;
	}
	if ( move ) {
		if ( siegePicking && siegeCapturedFeed >= 0 ) {
			DragSiegeFeedJK3MP( siegeCapturedFeed );
		} else if ( siegePicking && siegeCapture.active ) {
			siegeCapture.Drag( voiceMouseY, siegeScrollLimit, siegeFirstLine );
		} else if ( siegePicking ) {
			FocusSiegePointerJK3MP( *menu );
		} else {
			const int hit = jkx::VoiceHitJK3MP( voicePage, voiceMouseX, voiceMouseY );
			if ( hit >= 0 && hit != voiceSelection ) {
				voiceSelection = hit;
				ArenaMenuSoundMP( "menuroam" );
			}
		}
		return;
	}
	const int  key	 = atoi( args.Argv( 2 ) );
	const int  count = jkx::VoiceRowsJK3MP( voicePage );
	const bool up	 = key == K_UPARROW || key == K_KP_UPARROW || key == K_JOY9 || key == K_MWHEELUP;
	const bool down =
		key == K_DOWNARROW || key == K_KP_DOWNARROW || key == K_JOY10 || key == K_MWHEELDOWN || key == K_TAB;
	if ( up || down ) {
		voicePointer = false;
		voiceSelection =
			up ? ( voiceSelection <= 0 ? count : voiceSelection - 1 ) : ( voiceSelection + 1 ) % ( count + 1 );
		ArenaMenuSoundMP( "menuroam" );
		return;
	}
	const bool click	= key == K_MOUSE1 || key == K_MOUSE2;
	const int  shortcut = jkx::VoiceShortcutJK3MP( voicePage, key );
	int		   choice	= voiceSelection;
	if ( click ) {
		// ingame_voicechat.menu requests outOfBoundsClick. A click on a
		// gap inside the frame must not invoke the previously focused row.
		if ( jkx::VoiceOutsideJK3MP( voiceMouseX, voiceMouseY ) ) {
			CloseVoiceJK3MP( );
			return;
		}
		choice = jkx::VoiceHitJK3MP( voicePage, voiceMouseX, voiceMouseY );
		if ( choice < 0 ) {
			return;
		}
	} else if ( shortcut >= 0 ) {
		choice = shortcut;
	} else if ( key == K_ESCAPE || key == K_JOY4 || key == K_BACKSPACE ) {
		CloseVoiceJK3MP( );
		return;
	} else if ( key != K_ENTER && key != K_KP_ENTER && key != K_JOY3 ) {
		return;
	}
	if ( choice == count || choice < 0 ) {
		CloseVoiceJK3MP( );
	} else if ( !voicePage ) {
		voicePage	   = choice + 1;
		voiceSelection = 0;
		voicePointer   = click;
		ArenaMenuSoundMP( "menuroam" );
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
	DrawArenaPopupMP( false, false );
	// The title's second material stage scrolls static over the additive gradient.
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
