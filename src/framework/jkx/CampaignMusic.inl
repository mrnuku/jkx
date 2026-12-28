// Copyright (C) 2026 JKX
// Outcast main.menu executes music once on open. The retained page can
// change titles in place, so follow the active campaign across sibling pages.
static void Session_CampaignMusic( idSoundWorld *world, idUserInterface *page, bool inGame, bool &active ) {
	if ( !world || inGame || !page ) {
		if ( active && world ) {
			world->PlayShaderDirectly( "", 2 );
		}
		active = false;
		return;
	}
	const bool main = page->State( ).GetBool( "jk.open" ) && !page->State( ).GetBool( "jk.academy" );
	if ( !active && !main ) {
		return;
	}
	const bool sibling = page->State( ).GetInt( "jk.load" ) == 2 || page->State( ).GetInt( "jk.bindTitle" ) == 2 ||
						 page->State( ).GetInt( "jk.deviceTitle" ) == 2 || page->State( ).GetInt( "jk.setup" ) == 2;
	const bool outcast = main || ( !page->State( ).GetBool( "jk.arena" ) && sibling );
	if ( active != outcast ) {
		// Channel two is the session's "music" command, independent of UI cues.
		world->PlayShaderDirectly( outcast ? "jkx/jk2/music/main" : "main_menu", 2 );
		active = outcast;
	}
}
