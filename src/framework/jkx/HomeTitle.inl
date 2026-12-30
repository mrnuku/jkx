// Copyright (C) 2026 JKX
static const char *Session_TitlePath( idUserInterface *cached ) {
	if ( !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) &&
		 !idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" ) ) {
		// Avoid probing the archive banks on every presentation frame.
		if ( ( cached && !idStr::Icmp( cached->Name( ), "guis/menu/jedi.rui" ) ) ||
			 jkx::InstalledHomes( ).Resolve( jkx::PreferredHome( ) ).title ) {
			return "guis/menu/jedi.rui";
		}
	}
	return RETAINED_TITLE_GUI;
}

static void Session_PublishJediHome( idUserInterface *gui, jkx::home_t home, jkx::homeAvailability_t installed ) {
	jkx::RememberHome( home );
	gui->SetStateBool( "jedi.active", true );
	gui->SetStateString( "jedi.variant", jkx::HomeName( home ) );
	gui->SetStateBool( "jedi.title", installed.Supports( { home.title == 2 ? 3 : 2, home.multiplayer } ) );
	gui->SetStateBool( "jedi.mode", installed.Supports( { home.title, !home.multiplayer } ) );
	gui->SetStateBool( "jedi.leaving", false );
	gui->SetStateBool( "jedi.credits", false );
	gui->SetStateString( "jedi.route", "" );
	if ( home.title == 2 ) {
		Session_PublishOutcastLogo( gui );
	} else {
		gui->SetStateString( "jk.logo", "" );
	}
	gui->StateChanged( common->GetPresentationTime( ) );
}

void idSessionLocal::HandleJediHome( idUserInterface *gui ) {
#ifndef ID_DEDICATED
	if ( mapSpawned || !gui || gui != guiRetainedTitle || gui != guiRetainedHome || guiActive != guiMainMenu ||
		 retainedPagePending || !gui->State( ).GetBool( "jedi.active" ) ) {
		return;
	}
	const jkx::homeAvailability_t installed = jkx::InstalledHomes( );
	jkx::home_t					  home		= jkx::ParseHome( gui->State( ).GetString( "jedi.variant" ) );
	if ( !installed.Supports( home ) ) {
		return;
	}
	const idStr route	= gui->State( ).GetString( "jedi.route" );
	const bool	leaving = gui->State( ).GetBool( "jedi.leaving" );
	if ( gui->State( ).GetBool( "jedi.credits" ) ) {
		if ( route == "creditsBack" ) {
			gui->SetStateBool( "jedi.credits", false );
			gui->StateChanged( common->GetPresentationTime( ) );
			gui->HandleNamedEvent( "jediStay" );
			if ( menuSoundWorld ) {
				menuSoundWorld->PlayShaderDirectly( home.title == 2 ? "sound/jk2/interface/button1"
																	: "sound/jk3/interface/esc" );
				if ( home.title == 2 )
					menuSoundWorld->PlayShaderDirectly(
						home.multiplayer ? "jkx/jk2mp/music/main" : "jkx/jk2/music/main", 2 );
			}
		}
		return;
	}
	if ( leaving ) {
		if ( route == "confirm" ) {
			HandleRetainedSessionRequest( gui, "quit" );
		} else if ( route == "stay" ) {
			gui->HandleNamedEvent( "jediStay" );
			if ( menuSoundWorld ) {
				menuSoundWorld->PlayShaderDirectly( home.title == 3 ? "sound/jk3/interface/esc"
																	: "sound/jk2/interface/button1" );
			}
		}
		return;
	}
	if ( route == "exit" || route == "escape" ) {
		if ( menuSoundWorld ) {
			const char *escape = home.title == 2	? "sound/jk2/interface/menuroam"
								 : home.multiplayer ? "sound/jk3/interface/esc"
													: "sound/jk3/interface/menuroam";
			menuSoundWorld->PlayShaderDirectly( route == "escape" ? escape
												: home.title == 3 ? "sound/jk3/weapons/saber/saberoff"
																  : "saber_off" );
		}
		gui->HandleNamedEvent( "jediQuit" );
		return;
	}
	if ( route == "title" || route == "mode" ) {
		if ( route == "title" ) {
			home.title = home.title == 2 ? 3 : 2;
		} else {
			home.multiplayer = !home.multiplayer;
		}
		if ( installed.Supports( home ) ) {
			Session_PublishJediHome( gui, home, installed );
			// A title or mode switch keeps the same document active.
			gui->HandleNamedEvent( "jediStay" );
			if ( menuSoundWorld ) {
				menuSoundWorld->PlayShaderDirectly( home.title == 3 ? "sound/jk3/interface/button1"
																	: "sound/jk2/interface/button1" );
			}
		}
		return;
	}
	if ( route == "credits" ) {
		// Both Outcast credits.menu files contain a placeholder. Academy MP
		// opens creditsMenu without supplying that page. Show the title roll.
		if ( home.title == 3 && !home.multiplayer )
			return;
		gui->SetStateInt( "jedi.creditStart", common->GetPresentationTime( ) );
		gui->SetStateBool( "jedi.credits", true );
		gui->StateChanged( common->GetPresentationTime( ) );
		if ( menuSoundWorld ) {
			menuSoundWorld->PlayShaderDirectly( home.title == 3 ? "sound/jk3/interface/button1"
																: "sound/jk2/interface/button1" );
			if ( home.title == 2 )
				menuSoundWorld->PlayShaderDirectly( "jkx/jk2/music/credits", 2 );
		}
	} else if ( home.multiplayer ) {
		OpenJediArenaAction( route.c_str( ), home.title );
	} else {
		if ( menuSoundWorld && route != "newGame" ) {
			menuSoundWorld->PlayShaderDirectly( home.title == 3 ? "sound/jk3/interface/button1"
																: "sound/jk2/interface/button1" );
		}
		OpenJediCampaignAction( route.c_str( ), home.title );
	}
#endif
}
