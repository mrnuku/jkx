// Copyright (C) 2026 JKX
// The retained title document stays loaded behind sibling pages. Follow the
// selected home across those pages, including title and mode changes in place.
static void Session_CampaignMusic( idSoundWorld *world, idUserInterface *title, bool inGame, jkx::home_t &active ) {
	if ( !world || inGame || !title ) {
		if ( active.title && world ) {
			world->PlayShaderDirectly( "", 2 );
		}
		active = { };
		return;
	}

	const jkx::home_t home = title->State( ).GetBool( "jedi.active" ) ? jkx::PreferredHome( ) : jkx::home_t{ };
	if ( active.title == home.title && active.multiplayer == home.multiplayer ) {
		return;
	}

	// Channel two belongs to the session music command. Academy's SP
	// ui/main.menu has no music command. Stop any previous loop there.
	const char *shader = "main_menu";
	if ( home.title == 2 ) {
		shader = home.multiplayer ? "jkx/jk2mp/music/main" : "jkx/jk2/music/main";
	} else if ( home.title == 3 ) {
		shader = home.multiplayer ? "jkx/jk3mp/music/main" : "";
	}
	world->PlayShaderDirectly( shader, 2 );
	active = home;
}
