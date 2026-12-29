// Copyright (C) 2026 JKX
namespace jkx {
homeAvailability_t InstalledHomes( ) {
	if ( idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ) {
		return { };
	}
	bool outcast = true;
	bool academy = true;
#if defined( JKX_SETUP ) && defined( USE_SDL3 ) && !defined( ID_DEDICATED )
	if ( const jkxSetup::Settings *settings = jkxSetup::Active( ) ) {
		outcast = !settings->outcast.IsEmpty( );
		academy = !settings->academy.IsEmpty( );
	}
#endif
	// Look for converted interface banks in the mounted VFS. Compiled maps
	// can be evicted independently and retail paths may already be offline.
	return { outcast && fileSystem->ReadFile( "def/jk2/controls.def", NULL ) > 0,
			 outcast && fileSystem->ReadFile( "def/jk2mp_hud_text.def", NULL ) > 0,
			 academy && fileSystem->ReadFile( "def/jk3/controls.def", NULL ) > 0,
			 academy && fileSystem->ReadFile( "def/jk3mp_hud_text.def", NULL ) > 0 };
}

home_t PreferredHome( ) {
	return ParseHome( cvarSystem->GetCVarString( "ui_jediHome" ) );
}

void RememberHome( home_t choice ) {
	const char *name = HomeName( choice );
	if ( *name && InstalledHomes( ).Supports( choice ) ) {
		cvarSystem->SetCVarString( "ui_jediHome", name );
	}
}
} // namespace jkx
