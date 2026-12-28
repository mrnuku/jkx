// Copyright (C) 2026 JKX
static void MenuFunctionKey( int key ) {
	// OpenJK Menu_HandleKey lets developer F12 choose the encoder. Only
	// redirect the default screenshot binding, after the menu declines it.
	if ( key == K_F12 && com_developer.GetBool( ) && !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) &&
		 idKeyInput::KeyIsBoundTo( key, "screenshot" ) ) {
		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "screenshot_ui\n" );
		return;
	}
	idKeyInput::ExecKeyBinding( key );
}

#include "Notice.h"

void idSessionLocal::PrepareClassicNotice( msgBoxType_t type, const char *fire_yes, const char *&title ) {
	if ( guiMsg && guiMsg == guiMsgRetained ) {
		const char *map =
			mapSpawned ? mapSpawnData.serverInfo.GetString( "si_map" ) : cvarSystem->GetCVarString( "si_map" );
		// Only a rejected connection password reopens the JK password menu.
		const bool retry   = type == MSG_PROMPT && fire_yes && !idStr::Cmp( fire_yes, "passprompt_ok" ) &&
							 !idStr::Icmp( guiMsg->Name( ), RETAINED_MSGBOX_GUI );
		const int  classic = type == MSG_OK || retry
								 ? jkx::ClassicNoticeTitle( cvarSystem->GetCVarString( "fs_game" ),
															cvarSystem->GetCVarString( "cg_hudStyle" ),
															guiActive ? &guiActive->State( ) : NULL, map )
								 : 0;
		const int  variant = type == MSG_OK ? classic : 0;
		guiMsg->SetStateInt( "jk.retry", retry ? classic : 0 );
		guiMsg->SetStateInt( "jk.notice", variant );
		if ( variant && ( !title || !*title ) ) {
			title = common->GetLanguageDict( )->GetString( variant == 3 ? "#str_91211500" : "#str_90071500" );
		}
	}
}

bool idSessionLocal::FinishClassicPassword( msgBoxType_t type, const char *&answer ) {
	if ( type == MSG_PROMPT && guiMsg == guiMsgRetained && guiMsg->State( ).GetInt( "jk.retry" ) ) {
		if ( msgRetIndex >= 0 && menuSoundWorld && guiMsg->State( ).GetInt( "jk.retry" ) == 3 ) {
			menuSoundWorld->PlayShaderDirectly(
				guiMsg->State( ).GetBool( "jk.escaped" ) ? "sound/jk3/interface/esc" : "sound/jk3/interface/button1" );
		}
		if ( msgRetIndex == 0 ) {
			guiMsg->State( ).GetString( "jk.secret", "", msgFireBack[ 0 ] );
		}
		guiMsg->SetStateString( "jk.secret", "" );
		answer = msgRetIndex == 0 ? msgFireBack[ 0 ].c_str( ) : NULL;
		return true;
	}
	return false;
}
