// Copyright (C) 2026 JKX
void idSessionLocal::OpenJediArenaAction( const char *route, int title ) {
#ifndef ID_DEDICATED
	if ( mapSpawned || !guiMainMenu || guiActive != guiMainMenu || !guiRetainedTitle ||
		 guiRetainedHome != guiRetainedTitle || !guiRetainedTitle->State( ).GetBool( "jedi.active" ) || !route ||
		 !jkx::InstalledHomes( ).Supports( { title, true } ) ) {
		return;
	}
	const idStr action = route;
	// Outcast has Rules on main.menu. Academy moves it to multiplayer.menu
	// and opens player.menu from the vacated slot.
	if ( action != "play" && action != "controls" && action != "settings" &&
		 action != ( title == 3 ? "profile" : "rules" ) ) {
		return;
	}
	idUserInterface *page = RetainedMultiplayerPage( );
	if ( !page ) {
		return;
	}
	jkx::RememberHome( { title, true } );
	// The separate title already owns main.menu. Activate the existing
	// multiplayer.menu at Play before dispatching its sibling actions.
	page->SetStateBool( "play.extended", false );
	page->SetStateBool( "play.leaving", false );
	page->SetStateInt( "jk.stage", 0 );
	OpenClassicArenaPage( action );
#endif
}
