// Copyright (C) 2026 JKX
// Both main.menu and the difficulty page can go straight to these siblings.
// The retained title owns the handoff even if we started on newgame.menu.
void idSessionLocal::OpenJediCampaignAction( const char *route, int title ) {
#ifndef ID_DEDICATED
	if ( mapSpawned || !guiMainMenu || guiActive != guiMainMenu || !guiRetainedHome ||
		 guiRetainedHome != guiRetainedTitle || retainedPagePending || !route ||
		 !jkx::InstalledHomes( ).Supports( { title, false } ) ) {
		return;
	}
	if ( !idStr::Icmp( route, "newGame" ) ) {
		OpenClassicCampaignPage( title, "newGame" );
		return;
	}
	if ( !idStr::Icmp( route, "controls" ) ) {
		OpenRetainedControlsRoute( );
		if ( guiActive && guiActive == guiRetainedControls ) {
			guiActive->SetStateInt( "jk.bindTitle", title );
			PublishRetainedControls( guiActive );
			guiActive->HandleNamedEvent( "jkBindings" );
		}
		return;
	}
	const bool settings = !idStr::Icmp( route, "settings" );
	if ( !settings && idStr::Icmp( route, "loadGame" ) ) {
		return;
	}
	if ( !BeginRetainedPage( route ) || !retainedPagePending ) {
		return;
	}
	if ( title == 2 ) {
		game->HandleMainMenuCommands( "jkCampaign", retainedPagePending );
	}
	if ( settings ) {
		retainedPagePending->SetStateInt( "jk.setup", title );
	} else {
		retainedPagePending->SetStateInt( "jk.load", title );
		PublishRetainedLoadPage( retainedPagePending, -1, NULL );
	}
#endif
}
