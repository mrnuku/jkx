// Copyright (C) 2026 JKX
bool idSessionLocal::HandleClassicMultiplayerRequest( idUserInterface *gui, const char *request ) {
	const char *const choices[] = { "jkTeamSkin", "jkMoveStyle" };
	int				  field, option;
	if ( Session_RetainedValueRequest( request, choices, 2, field, option ) ) {
		const auto &state = gui->State( );
		if ( !state.GetBool( "play.classic" ) || !state.GetBool( "play.academy" ) || state.GetBool( "play.extended" ) ||
			 state.GetBool( "play.leaving" ) || state.GetBool( "setup.open" ) || option < 0 ) {
			return true;
		}
		if ( !field ) {
			const int current = state.GetInt( "jk.teamSkin" );
			if ( state.GetInt( "play.page" ) != 7 || state.GetInt( "jk.stage" ) || option >= 3 || current == option ) {
				return true;
			}
			// ProfileHeads filters by family during a skin change. Any other
			// entry in a three-way list is exactly one step in either direction.
			gui->SetStateString( "play.command", "profile" );
			gui->SetStateString( "jk.action", "skin" );
			gui->SetStateInt( "jk.option", option == ( current + 1 ) % 3 ? 1 : -1 );
		} else {
			if ( state.GetInt( "play.page" ) != 5 || option >= 6 || state.GetInt( "play.stance" ) == option ) {
				return true;
			}
			gui->SetStateString( "play.command", "select" );
			gui->SetStateInt( "play.pick", 100 + option );
		}
		request = "multiplayerPanel";
	}
	if ( !idStr::Icmp( request, "multiplayerPanel" ) ) {
		if ( !gui->State( ).GetBool( "play.classic" ) || gui->State( ).GetBool( "setup.open" ) ) {
			return true;
		}
		const bool	academy = gui->State( ).GetBool( "play.academy" );
		const idStr command = gui->State( ).GetString( "play.command" );
		const bool	leaving = gui->State( ).GetBool( "play.leaving" );
		const int	page	= gui->State( ).GetInt( "play.page" );
		const bool	demoRow = command == "recording";
		if ( demoRow || command == "playRecording" || command == "newer" || command == "older" ) {
			if ( leaving || page != 6 ) {
				return true;
			}
			const int now	= common->GetPresentationTime( );
			const int until = gui->State( ).GetInt( "play.demoUntil" );
			gui->SetStateInt( "play.demoUntil", 0 );
			if ( demoRow ) {
				const int row = gui->State( ).GetInt( "play.pick", "-1" );
				if ( row < 0 || row >= RETAINED_DEMO_ROWS || retainedDemoFirst + row >= retainedDemoRows.Num( ) ) {
					return true;
				}
				// Both ListBox_HandleKey paths use 300 ms. A page change or
				// the first click on another recording starts a fresh pair.
				const bool again = now < until && retainedDemoSelected == retainedDemoFirst + row;
				gui->SetStateInt( "demos.pick", row );
				HandleRetainedDemosRequest( gui, "demosSelect" );
				if ( !again ) {
					gui->SetStateInt( "play.demoUntil", now + 300 );
					return true;
				}
			} else if ( command != "playRecording" ) {
				HandleRetainedDemosRequest( gui, command == "newer" ? "demosNewer" : "demosOlder" );
				return true;
			}
			if ( gui->State( ).GetBool( "demos.canPlay" ) ) {
				if ( menuSoundWorld ) {
					menuSoundWorld->PlayShaderDirectly( academy ? "sound/jk3/interface/button1"
																: "sound/jk2/interface/button1" );
				}
				HandleRetainedDemosRequest( gui, "demosPlay" );
			}
			return true;
		}
		gui->SetStateInt( "play.demoUntil", 0 );
		if ( command == "profile" && ( !academy || leaving ) ) {
			return true;
		}
		if ( academy && !leaving && ( command == "profile" || page == 7 ) ) {
			const bool	edit   = command == "profile";
			const int	stage  = gui->State( ).GetInt( "jk.stage" );
			const idStr action = edit ? gui->State( ).GetString( "jk.action" ) : "leave";
			if ( !game || ( page != 7 && action != "roster" ) ) {
				return true;
			}
			if ( page == 7 && !stage && ( !edit || action == "name" || action == "custom" || action == "next" ) ) {
				// player.menu publishes the edited name on close, independently
				// of a later cancellation in the character editor.
				const idStr name = gui->State( ).GetString( "jk.playerName" );
				if ( !name.IsEmpty( ) && name.Length( ) <= RETAINED_MP_NAME_BYTES ) {
					cvarSystem->SetCVarString( "ui_name", name );
					cvarSystem->SetCVarString( "gui_ui_name", name );
				}
			}
			if ( action == "roster" ) {
				gui->SetStateString( "jk.playerName", cvarSystem->GetCVarString( "ui_name" ) );
				gui->SetStateString( "play.body", "" );
				gui->SetStateInt( "play.deadline", 0 );
			}
			if ( !edit && stage == 2 ) {
				gui->SetStateString( "jk.action", "leave" );
				game->HandleMainMenuCommands( "jkArenaProfile", gui );
				// ArenaProfileJK3MP keeps the editor open when the saber
				// selection cannot be applied. Do not lose that draft on Back.
				if ( gui->State( ).GetInt( "jk.stage" ) == 2 && guiRetainedTitle &&
					 guiRetainedTitle->State( ).GetBool( "jedi.active" ) ) {
					return true;
				}
			}
			if ( edit ) {
				game->HandleMainMenuCommands( "jkArenaProfile", gui );
				if ( menuSoundWorld && action != "scrollHeads" && action != "name" ) {
					menuSoundWorld->PlayShaderDirectly(
						action == "type"							 ? "jk3/saber_menu/choose_saber"
						: action == "escape"						 ? "sound/jk3/interface/menuroam"
						: ( action == "left" || action == "right" )	 ? "jk3/saber_menu/choose_hilt"
						: ( action == "blade" || action == "other" ) ? "jk3/saber_menu/choose_blade"
																	 : "sound/jk3/interface/button1" );
				}
				gui->StateChanged( common->GetPresentationTime( ) );
				// The title opens the roster after the Play document has activated.
				if ( action == "roster" ) {
					gui->HandleNamedEvent( "jkRosterShow" );
				} else if ( page != gui->State( ).GetInt( "play.page" ) ) {
					gui->HandleNamedEvent( "jkPlayShow" );
				}
				return true;
			}
		}
		// Back from multiplayer.menu, Outcast rules or Academy player.menu
		// returns to the real title after the profile's close actions above.
		if ( !mapSpawned && !leaving && guiRetainedTitle && guiRetainedTitle->State( ).GetBool( "jedi.active" ) &&
			 ( ( command == "title" && page == -1 ) || ( command == "return" && page == ( academy ? 7 : 0 ) ) ) ) {
			if ( menuSoundWorld ) {
				menuSoundWorld->PlayShaderDirectly( !academy	? "sound/jk2/interface/button1"
													: page == 7 ? "sound/jk3/interface/menuroam"
																: "sound/jk3/interface/esc" );
			}
			HandleRetainedMultiplayerPageRequest( gui, "multiplayerBack" );
			return true;
		}
		if ( menuSoundWorld ) {
			menuSoundWorld->PlayShaderDirectly( command == "exit"
													? ( academy ? "sound/jk3/weapons/saber/saberoff" : "saber_off" )
												: academy ? "sound/jk3/interface/button1"
														  : "sound/jk2/interface/button1" );
		}
		if ( command == "confirm" ) {
			if ( leaving ) {
				ExitMenu( );
				common->Quit( );
			}
			return true;
		}
		gui->SetStateBool( "play.leaving", command == "exit" );
		if ( command == "demos" && !leaving ) {
			if ( !*gui->State( ).GetString( "play.label36" ) || !*gui->State( ).GetString( "play.label37" ) ) {
				HandleRetainedMultiplayerPageRequest( gui, "multiplayerDemos" );
				return true;
			}
			gui->SetStateInt( "play.page", 6 );
			retainedDemoFilter = 0;
			retainedDemoSearch.Clear( );
			PublishRetainedDemosPage( gui, NULL, 0, NULL );
		} else if ( command == "rules" ) {
			Session_ArenaRules( gui, academy, 0, -1 );
		} else if ( command == "select" && page >= 0 && page <= 5 ) {
			const int row = gui->State( ).GetInt( "play.pick" );
			if ( !page && row >= 0 && row < ( academy ? 5 : 4 ) ) {
				Session_ArenaRules( gui, academy, row + 1, -1 );
			} else if ( page > 0 ) {
				Session_ArenaRules( gui, academy, page, row );
			}
		} else if ( command == "solo" && academy ) {
			if ( RetainedCreateServerPage( ) ) {
				guiRetainedCreate->SetStateBool( "create.solo", true );
				BeginRetainedSubpage( gui, true, RETAINED_SUBPAGE_CREATE_SERVER );
			}
			return true;
		} else if ( command == "controls" || command == "settings" ) {
			ReturnRetainedPage( );
			if ( command == "controls" ) {
				OpenRetainedControlsRoute( true );
				if ( guiActive && guiActive == guiRetainedControls ) {
					guiActive->SetStateBool( "jk.arena", true );
					guiActive->SetStateInt( "jk.bindTitle", academy ? 3 : 2 );
					PublishRetainedControls( guiActive );
					guiActive->HandleNamedEvent( "jkBindings" );
				}
			} else if ( guiRetainedHome ) {
				HandleRetainedSessionRequest( guiRetainedHome, "settings" );
				if ( retainedPagePending ) {
					retainedPagePending->SetStateBool( "jk.arena", true );
					retainedPagePending->SetStateInt( "jk.setup", academy ? 3 : 2 );
					// Outcast opens at Player. Academy moved Profile to the top bar.
					if ( !academy && Session_OutcastProfile( retainedPagePending, 0 ) ) {
						retainedPagePending->SetStateBool( "jk.video", false );
						retainedPagePending->SetStateBool( "jk.player", true );
					}
				}
			}
			return true;
		} else if ( command == "title" || ( page == -2 && ( command == "exit" || command == "stay" ) ) ) {
			gui->SetStateInt( "play.page", -2 );
		} else {
			gui->SetStateInt( "play.page", -1 );
		}
		if ( academy && gui->State( ).GetInt( "play.page" ) == 5 ) {
			const char *cue = Session_ArenaDemo( gui, false );
			if ( menuSoundWorld && cue ) {
				menuSoundWorld->PlayShaderDirectly( cue );
			}
		} else {
			gui->SetStateInt( "play.deadline", 0 );
			gui->SetStateString( "play.body", "" );
		}
		gui->StateChanged( common->GetPresentationTime( ) );
		if ( page != gui->State( ).GetInt( "play.page" ) && !gui->State( ).GetBool( "play.leaving" ) ) {
			gui->HandleNamedEvent( "jkPlayShow" );
		}
		return true;
	}
	if ( !idStr::Icmp( request, "multiplayerSetup" ) && gui->State( ).GetBool( "play.classic" ) &&
		 gui->State( ).GetBool( "play.academy" ) && !gui->State( ).GetBool( "play.extended" ) ) {
		gui->SetStateString( "play.command", "profile" );
		gui->SetStateString( "jk.action", "roster" );
		HandleRetainedMultiplayerPageRequest( gui, "multiplayerPanel" );
		return true;
	}
	return false;
}

static void Session_ResetArenaSolo( idUserInterface *gui ) {
	gui->SetStateBool( "create.solo", false );
}

void idSessionLocal::UpdateClassicArenaDemo( ) {
	if ( guiRetainedMpPage && guiActive == guiRetainedMpPage && guiActive->State( ).GetInt( "play.page" ) == 5 &&
		 guiActive->State( ).GetBool( "play.academy" ) && guiActive->State( ).GetBool( "play.classic" ) ) {
		const int deadline = guiActive->State( ).GetInt( "play.deadline" );
		if ( deadline && common->GetPresentationTime( ) > deadline ) {
			const char *cue = Session_ArenaDemo( guiActive, true );
			if ( menuSoundWorld && cue ) {
				menuSoundWorld->PlayShaderDirectly( cue );
			}
			guiActive->StateChanged( common->GetPresentationTime( ) );
		}
	}
}
