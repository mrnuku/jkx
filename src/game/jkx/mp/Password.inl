// Copyright (C) 2026 JKX
#pragma once

#include "Password.h"

namespace jkx {
static idCVar g_needpass( "g_needpass", "0", CVAR_GAME | CVAR_BOOL | CVAR_SERVERINFO | CVAR_ROM,
						  "the server requires a password to join" );

// Quake 4 exposes a separate operator switch. A title map borrows its
// serverinfo slot for the native browser, not its admission policy.
static bool passwordMirrorActive = false;
static bool priorUsePass = false;

static void RestorePasswordMP( ) {
	if ( !passwordMirrorActive ) {
		return;
	}
	passwordMirrorActive = false;
	if ( cvarSystem->GetCVarBool( "si_usePass" ) == g_needpass.GetBool( ) ) {
		cvarSystem->SetCVarBool( "si_usePass", priorUsePass );
	}
	g_needpass.SetBool( false );
	// The next map's serverinfo can already have been copied before unload.
	cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "publishSI g_needpass si_usePass\n" );
}

static void UpdatePasswordMP( gameTitle_t title, bool registering ) {
	if ( !passwordMirrorActive ) {
		priorUsePass = cvarSystem->GetCVarBool( "si_usePass" );
		passwordMirrorActive = true;
	}
	const char *password = cvarSystem->GetCVarString( "g_password" );
	if ( title == GAME_JK3 && idStr::FindChar( password, '%' ) >= 0 ) {
		idStr normalized = password;
		normalized.ReplaceChar( '%', PasswordCharacterMP( true, '%' ) );
		cvarSystem->SetCVarString( "g_password", normalized );
		password = cvarSystem->GetCVarString( "g_password" );
	}

	const bool required = PasswordRequiredMP( password );
	const bool changed = required != g_needpass.GetBool( ) || required != cvarSystem->GetCVarBool( "si_usePass" );
	if ( changed ) {
		g_needpass.SetBool( required );
		cvarSystem->SetCVarBool( "si_usePass", required );
	}
	if ( registering || changed ) {
		// Native browser packets prioritize si_usePass when space is tight.
		// Publish only these two bits. A full rescan could commit pending map
		// changes and no password material belongs in serverinfo or chat.
		cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "publishSI g_needpass si_usePass\n" );
	}
}
} // namespace jkx
