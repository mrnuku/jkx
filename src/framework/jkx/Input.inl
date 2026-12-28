// Copyright (C) 2026 JKX
#include "../ControlInput.inl"

// Academy's Item_TextField_Paste feeds the same characters as typing.
// Decode the platform clipboard like SDL text input. Never pass clipboard
// text to the command parser or synthesize another Ctrl-V from its contents.
static void Session_PasteArenaName( ) {
	char *text = Sys_GetClipboardData( );
	if ( !text ) {
		return;
	}
	int length = 0;
	while ( length < 2047 && text[ length ] ) {
		++length;
	}
	for ( int i = 0; i < length; ) {
		unsigned int codePoint = 0;
		const int	 bytes	   = LangDict_DecodeUtf8( text + i, length - i, codePoint );
		if ( bytes <= 0 ) {
			++i;
			continue;
		}
		i += bytes;
		if ( codePoint >= 32 && codePoint <= 255 && codePoint != 127 ) {
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "forceMenu paste %u", codePoint ) );
		}
	}
	Mem_Free( text );
}

bool idSessionLocal::HandleClassicCapture( const sysEvent_t *event ) {
	// Release the original scrollbar before a covering console or GUI takes
	// input. Focus loss can clear key state without delivering a mouse-up.
	if ( classicMenu.capture != openq4::MENU_CAPTURE_NONE ) {
		const bool click = event->evType == SE_KEY && event->evValue == classicMenu.button;
		const bool pressed =
			event->evType == SE_KEY && event->evValue2 && event->evValue >= K_MOUSE1 && event->evValue <= K_MOUSE3;
		const bool held = click ? event->evValue2 != 0 : idKeyInput::IsDown( classicMenu.button );
		const bool covered =
			!mapSpawned || movieCount || guiActive || guiTest || console->Active( ) || RetainedUI_IsOpen( );
		if ( openq4::EndPointerCapture( classicMenu.capture, held, covered, pressed ) ) {
			const bool voice	= classicMenu.capture == openq4::MENU_CAPTURE_VOICE;
			classicMenu.capture = openq4::MENU_CAPTURE_NONE;
			if ( mapSpawned && cvarSystem->GetCVarBool( voice ? "ui_voiceMenu" : "ui_forceMenu" ) ) {
				cmdSystem->BufferCommandText( CMD_EXEC_NOW, voice ? "voiceMenuInput release" : "forceMenu release" );
				if ( !NativeInput_SessionCurrent( ) ) {
					return true;
				}
			}
		}
	}
	if ( movieCount != 0 ) {
		const unsigned int elapsed = static_cast<unsigned int>( eventLoop->Milliseconds( ) ) - movieStart;
		if ( event->evType == SE_KEY && event->evValue2 == 1 && elapsed >= 1200 &&
			 ( event->evValue == K_ESCAPE || event->evValue == K_SPACE || event->evValue == K_MOUSE1 ||
			   event->evValue == K_JOY1 ) ) {
			StopMovie( "skip", true );
		}
		return true;
	}
	return false;
}

bool idSessionLocal::HandleClassicInput( const sysEvent_t *event ) {
	if ( cvarSystem->GetCVarBool( "ui_voiceMenu" ) ) {
		if ( event->evType == SE_MOUSE ) {
			cmdSystem->BufferCommandText( CMD_EXEC_NOW,
										  va( "voiceMenuInput move %d %d", event->evValue, event->evValue2 ) );
			return true;
		}
		if ( event->evType == SE_KEY && event->evValue2 == 1 ) {
			if ( event->evValue >= K_MOUSE1 && event->evValue <= K_MOUSE3 ) {
				classicMenu.button	= event->evValue;
				classicMenu.capture = openq4::MENU_CAPTURE_VOICE;
			}
			cmdSystem->BufferCommandText(
				CMD_EXEC_NOW, va( "voiceMenuInput key %d %d", event->evValue, idKeyInput::IsDown( K_CTRL ) ? 1 : 0 ) );
			return true;
		}
	}
	// The draft inhibits usercmd. Campaign pages still need the native
	// attack and mouse bindings for their pointer and the datapad toggle.
	const bool draft	= cvarSystem->GetCVarBool( "ui_forceMenu" );
	const int  nameEdit = draft ? cvarSystem->GetCVarInteger( "ui_playerNameEdit" ) : 0;
	if ( nameEdit ) {
		if ( event->evType == SE_CHAR ) {
			if ( event->evValue == 22 && nameEdit == 2 ) {
				Session_PasteArenaName( );
			} else {
				cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "forceMenu char %d", event->evValue ) );
			}
			return true;
		}
		if ( event->evType == SE_KEY && event->evValue2 == 1 ) {
			switch ( event->evValue ) {
				case K_BACKSPACE:
					return true; // SE_CHAR supplies Ctrl-H once.
				case K_PGUP:
				case K_PGDN:
				case K_KP_PGUP:
				case K_KP_PGDN:
					return true; // Keep paging out of the active name field.
				case K_DEL:
				case K_KP_DEL:
					cmdSystem->BufferCommandText( CMD_EXEC_NOW, "forceMenu delete" );
					return true;
				case K_INS:
				case K_KP_INS:
					cmdSystem->BufferCommandText( CMD_EXEC_NOW, "forceMenu insert" );
					return true;
			}
		}
	}
	if ( draft && event->evType == SE_MOUSE ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "forceMenu move %d %d", event->evValue, event->evValue2 ) );
		return true;
	}
	if ( event->evType == SE_KEY && event->evValue2 == 1 &&
		 ( draft || cvarSystem->GetCVarBool( "ui_campaignMenu" ) ) ) {
		const char *command = NULL;
		switch ( event->evValue ) {
			case K_UPARROW:
			case K_KP_UPARROW:
			case K_JOY9:
				command = "up";
				break;
			case K_TAB:
				command = "tab";
				break;
			case K_MWHEELUP:
				command = "wheelup";
				break;
			case K_MWHEELDOWN:
				command = "wheeldown";
				break;
			case K_PGUP:
			case K_KP_PGUP:
				command = "pgup";
				break;
			case K_PGDN:
			case K_KP_PGDN:
				command = "pgdn";
				break;
			case K_HOME:
			case K_KP_HOME:
				command = "home";
				break;
			case K_END:
			case K_KP_END:
				command = "end";
				break;
			case K_DOWNARROW:
			case K_KP_DOWNARROW:
			case K_JOY10:
				command = "down";
				break;
			case K_LEFTARROW:
			case K_KP_LEFTARROW:
			case K_JOY12:
				command = "left";
				break;
			case K_RIGHTARROW:
			case K_KP_RIGHTARROW:
			case K_JOY11:
				command = "right";
				break;
			case K_ENTER:
			case K_KP_ENTER:
			case K_JOY3:
				command = "enter";
				break;
			case K_BACKSPACE:
				command = draft ? "backspace" : NULL;
				break;
			case K_MOUSE1:
				if ( draft ) {
					classicMenu.button	= K_MOUSE1;
					classicMenu.capture = openq4::MENU_CAPTURE_FORCE;
				}
				command = draft ? "click" : NULL;
				break;
			case K_MOUSE2:
				command = draft ? "secondary" : NULL;
				break;
			case K_JOY4:
				command = "cancel";
				break;
		}
		if ( command ) {
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, va( "%s %s %d", draft ? "forceMenu" : "campaignMenuKey",
															command, idKeyInput::IsDown( K_CTRL ) ? 1 : 0 ) );
			return true;
		}
		if ( draft ) {
			return true;
		}
	}
	return false;
}

static bool Session_ClassicPause( bool mapSpawned ) {
	// The Classic pause document is painted by the game. Keep drawing
	// and polling its cursor while dropping elapsed single-player tics.
	return mapSpawned && !idAsyncNetwork::IsActive( ) && cvarSystem->GetCVarInteger( "ui_classicControls" ) != 0;
}

static void Session_RegisterClassicCommands( ) {
	cmdSystem->AddCommand( "classicHost", Session_ClassicHost, CMD_FL_SYSTEM, "open native menu from Classic pause" );
#ifndef ID_DEDICATED
	extern void Session_ClassicSlots( const idCmdArgs &args );
	cmdSystem->AddCommand( "classicSlots", Session_ClassicSlots, CMD_FL_SYSTEM, "access Classic campaign save slots" );
#endif
	cmdSystem->AddCommand( "classicStorage", Session_CampaignStorage, CMD_FL_SYSTEM,
						   "open retained save or load page" );
	cmdSystem->AddCommand( "classicKeyNames", Session_ControlNames, CMD_FL_SYSTEM, "refresh Classic action bindings" );
}
