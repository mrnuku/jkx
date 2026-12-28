// Copyright (C) 2026 JKX
#pragma once

// The legacy wristcomm supplies objective events and the non-retained
// fallback. Only opt in when JKX also supplies its own retained peer.
static bool JKXRetainedDatapad( const char *source, const char *document ) {
	if ( idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ||
		 idStr::IcmpPath( source, "guis/wristcomm.gui" ) ||
		 idStr::IcmpPath( document, "guis/hud/remastered_objectives.rui" ) ) {
		return false;
	}
	idFile *file = fileSystem->OpenFileRead( document, false, "jkx" );
	if ( !file ) {
		return false;
	}
	fileSystem->CloseFile( file );
	return true;
}
