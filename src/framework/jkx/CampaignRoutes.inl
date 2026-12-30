// Copyright (C) 2026 JKX
// A sibling of the Classic Play page must never re-enter a campaign,
// even when both titles and both single-player campaigns are installed.
void idSessionLocal::OpenClassicArenaPage( const idStr &route ) {
#ifndef ID_DEDICATED
	// Controls and Setup already restored the disconnected title on Back.
	if ( guiRetainedTitle && guiRetainedTitle->State( ).GetBool( "jedi.active" ) &&
		 ( route.IsEmpty( ) || route == "back" ) ) {
		return;
	}
	if ( mapSpawned || !OpenRetainedMultiplayerPage( ) || !guiActive ||
		 !guiActive->State( ).GetBool( "play.classic" ) ) {
		return;
	}
	if ( route == "profile" ) {
		HandleRetainedMultiplayerPageRequest( guiActive, "multiplayerSetup" );
	} else if ( route == "play" || route == "settings" || route == "controls" || route == "exit" ||
				( route == "rules" && !guiActive->State( ).GetBool( "play.academy" ) ) ) {
		guiActive->SetStateString( "play.command", route.c_str( ) );
		HandleRetainedMultiplayerPageRequest( guiActive, "multiplayerPanel" );
	}
#endif
}

#ifndef ID_DEDICATED
static void Session_CampaignRank( int rank ) {
	// Both newgame menus apply settings on open and on each selection.
	// Save the menu rank. CampaignSkill maps Master to Knight AI while
	// the lower handicap distinguishes the fourth choice.
	cvarSystem->SetCVarInteger( "g_skill", rank );
	cvarSystem->SetCVarInteger( "handicap", rank == 3 ? 50 : 100 );
	cvarSystem->SetCVarInteger( "cg_crosshairForceHint", rank < 2 );
}
#endif

// The PC menus close the entire stack before opening a sibling. Re-enter
// the selected campaign explicitly when both titles are installed.
void idSessionLocal::OpenClassicCampaignPage( int title, const idStr &route ) {
#ifndef ID_DEDICATED
	if ( mapSpawned || !guiMainMenu || guiActive != guiMainMenu || ( title != 2 && title != 3 ) ||
		 idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ||
		 idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" ) ) {
		return;
	}
	// Controls, Setup and Load have already returned to the title. Do
	// not open the nested campaign picker again when Back is requested.
	if ( guiRetainedTitle && guiRetainedTitle->State( ).GetBool( "jedi.active" ) &&
		 ( route.IsEmpty( ) || route == "back" ) ) {
		return;
	}
	if ( !jkx::InstalledHomes( ).Supports( { title, false } ) ) {
		return;
	}
	OpenCampaignSelector( false );
	if ( !guiActive || idStr::Icmp( guiActive->Name( ), RETAINED_SINGLEPLAYER_GUI ) ) {
		return;
	}
	HandleRetainedSessionRequest( guiActive, "campaigns" );
	if ( !guiActive || idStr::Icmp( guiActive->Name( ), RETAINED_SINGLEPLAYER_GUI ) ) {
		return;
	}
	jkx::RememberHome( { title, false } );
	guiActive->SetStateBool( "jk.academy", title == 3 );
	guiActive->StateChanged( common->GetPresentationTime( ) );
	if ( route == "newGame" ) {
		// Only the title starts Academy's animated newgame_first.menu.
		// Sibling buttons return directly to the stationary rank menu.
		guiActive->HandleNamedEvent( "jk-newGame" );
		PumpApplicationActions( guiActive );
	} else if ( route == "new" || route == "exit" ) {
		if ( route == "new" ) {
			Session_CampaignRank( 1 );
		}
		guiActive->HandleNamedEvent( route == "new" ? "jkRankShow" : "jkQuitShow" );
	} else if ( route == "load" || route == "controls" || route == "settings" ) {
		guiActive->HandleNamedEvent( route == "load"	   ? "jk-loadGame"
									 : route == "settings" ? "jk-settings"
														   : "jk-controls" );
		PumpApplicationActions( guiActive );
	}
#endif
}

#ifndef ID_DEDICATED

bool idSessionLocal::HandleClassicControlsRoute( idUserInterface *gui, const char *request ) {
	const int  title	   = gui->State( ).GetInt( "jk.bindTitle" );
	const int  deviceTitle = gui->State( ).GetInt( "jk.deviceTitle" );
	const bool back		   = !idStr::Icmp( request, "controlsBack" );
	if ( back && !title && ( deviceTitle == 2 || deviceTitle == 3 ) && retainedControlsCapture < 0 ) {
		gui->SetStateInt( "jk.deviceTitle", 0 );
		gui->SetStateInt( "jk.bindTitle", deviceTitle );
		PublishRetainedControls( gui );
		gui->HandleNamedEvent( "jkReturnDevices" );
		return true;
	}
	if ( ( title == 2 || title == 3 ) && ( back || !idStr::Icmp( request, "campaignMenu" ) ) ) {
		const idStr route = back ? "back" : gui->State( ).GetString( "jk.route" );
		if ( gui->State( ).GetBool( "jk.arena" ) ) {
			if ( retainedControlsCapture < 0 &&
				 ( back || route == "play" || route == "settings" || route == "exit" ||
				   ( title == 3 && route == "profile" ) || ( title == 2 && route == "rules" ) ) ) {
				ReturnRetainedControls( );
				OpenClassicArenaPage( route );
			}
			return true;
		}
		if ( retainedControlsCapture >= 0 ||
			 ( !back && route != "new" && route != "load" && route != "settings" && route != "exit" ) ) {
			return true;
		}
		// Academy's Controls exit button has no play command.
		if ( menuSoundWorld && ( back || route == "new" || ( route == "exit" && title == 2 ) ) ) {
			menuSoundWorld->PlayShaderDirectly( route == "exit" ? "saber_off"
												: title == 2	? "sound/jk2/interface/button1"
												: back			? "sound/jk3/interface/esc"
																: "sound/jk3/interface/button1" );
		}
		ReturnRetainedControls( );
		OpenClassicCampaignPage( title, route );
		return true;
	}
	return false;
}

// The two SP difficulty pages edit defaults for the next campaign. Never
// write into the active world's resolved settings, even from a paused game.
static void Session_EncounterMenu( idUserInterface *gui, const idStr &route ) {
	if ( route == "modifiers" ) {
		gui->SetStateInt( "jk.density", idMath::ClampInt( 1, 4, cvarSystem->GetCVarInteger( "jkx_enemyDensity" ) ) );
		gui->SetStateInt( "jk.variety", idMath::ClampInt( 0, 2, cvarSystem->GetCVarInteger( "jkx_enemyVariety" ) ) );
		gui->SetStateInt( "jk.equipment",
						  idMath::ClampInt( 0, 2, cvarSystem->GetCVarInteger( "jkx_enemyEquipment" ) ) );
		gui->SetStateInt( "jk.seed", Max( 0, cvarSystem->GetCVarInteger( "jkx_encounterSeed" ) ) );
		gui->SetStateBool( "jk.modifiers", true );
	} else if ( gui->State( ).GetBool( "jk.modifiers" ) ) {
		cvarSystem->SetCVarInteger( "jkx_enemyDensity",
									idMath::ClampInt( 1, 4, gui->State( ).GetInt( "jk.density" ) ) );
		cvarSystem->SetCVarInteger( "jkx_enemyVariety",
									idMath::ClampInt( 0, 2, gui->State( ).GetInt( "jk.variety" ) ) );
		cvarSystem->SetCVarInteger( "jkx_enemyEquipment",
									idMath::ClampInt( 0, 2, gui->State( ).GetInt( "jk.equipment" ) ) );
		cvarSystem->SetCVarInteger( "jkx_encounterSeed", Max( 0, gui->State( ).GetInt( "jk.seed" ) ) );
		gui->SetStateBool( "jk.modifiers", false );
	}
	gui->StateChanged( common->GetPresentationTime( ) );
	if ( route == "applyModifiers" ) {
		gui->HandleNamedEvent( "jk-refocusModifiers" );
	}
}

bool idSessionLocal::HandleClassicCampaignRequest( idUserInterface *gui, const char *request ) {
	const bool campaign = !idStr::Icmp( request, "campaigns" );
	const bool newGame	= !idStr::Icmp( request, "campaignNew" );
	const bool menu		= !idStr::Icmp( request, "campaignMenu" );
	if ( ( campaign || newGame || menu ) && !idStr::Icmp( gui->Name( ), RETAINED_SINGLEPLAYER_GUI ) &&
		 !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) &&
		 !idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" ) ) {
		const jkx::homeAvailability_t homes	  = jkx::InstalledHomes( );
		const bool					  outcast = homes.jk2sp;
		const bool					  academy = homes.jk3sp;
		if ( campaign ) {
			if ( outcast || academy ) {
				if ( outcast ) {
					game->HandleMainMenuCommands( "jkCampaign", gui );
				}
				const jkx::home_t home = homes.ForMode( jkx::PreferredHome( ), false );
				if ( !mapSpawned ) {
					jkx::RememberHome( home );
				}
				gui->SetStateBool( "jk.academy", home.title == 3 );
				gui->SetStateInt( "jk.rank", 1 );
				gui->SetStateInt( "jk.stage", 0 );
				gui->StateChanged( common->GetPresentationTime( ) );
				gui->HandleNamedEvent( "jkShow" );
			}
			return true;
		}
		const bool jaden = gui->State( ).GetBool( "jk.academy" );
		const int  rank	 = gui->State( ).GetInt( "jk.rank", "-1" );
		if ( !gui->State( ).GetBool( "jk.open" ) || rank < 0 || rank > 3 || !( jaden ? academy : outcast ) ) {
			return true;
		}
		const int  stage   = gui->State( ).GetInt( "jk.stage" );
		const bool leaving = gui->State( ).GetBool( "jk.leaving" );
		if ( stage < 0 || stage > 2 || ( !jaden && stage ) || ( leaving && stage ) ||
			 ( !menu && ( leaving || gui->State( ).GetBool( "jk.home" ) ) ) ) {
			return true;
		}
		if ( menu ) {
			const idStr route = gui->State( ).GetString( "jk.route" );
			if ( !stage && !leaving && !gui->State( ).GetBool( "jk.home" ) &&
				 ( route == "modifiers" || route == "applyModifiers" ) ) {
				Session_EncounterMenu( gui, route );
				return true;
			}
			const bool	leave = route == "exit";
			const bool	titleHome =
				!mapSpawned && guiRetainedTitle && guiRetainedTitle->State( ).GetBool( "jedi.active" );
			if ( !stage && !leaving && route == "home" ) {
				if ( menuSoundWorld ) {
					menuSoundWorld->PlayShaderDirectly( jaden ? "sound/jk3/interface/esc" : "saber_off" );
				}
				if ( titleHome ) {
					gui->HandleNamedEvent( "jkHide" );
					ReturnRetainedSinglePlayerHome( );
				}
				return true;
			}
			const bool back		  = ( stage == 1 && route == "back" ) || ( !stage && route == "cancel" );
			const bool first	  = !stage && jaden && route == "firstRank";
			const bool selectRank = first || ( !stage && route == "rank" );
			if ( leaving && ( route == "stay" || route == "confirmExit" ) ) {
				if ( menuSoundWorld ) {
					menuSoundWorld->PlayShaderDirectly( !jaden			  ? "sound/jk2/interface/button1"
														: route == "stay" ? "sound/jk3/interface/esc"
																		  : "sound/jk3/interface/button1" );
				}
				if ( route == "stay" ) {
					if ( titleHome ) {
						gui->HandleNamedEvent( "jkHide" );
						ReturnRetainedSinglePlayerHome( );
					} else {
						gui->HandleNamedEvent( "jkQuitHide" );
					}
				} else {
					ExitMenu( );
					common->Quit( );
				}
				return true;
			}
			if ( !back && !leave && !selectRank && route != "loadGame" && route != "settings" && route != "controls" ) {
				return true;
			}
			if ( menuSoundWorld ) {
				const char *off	   = jaden ? "sound/jk3/weapons/saber/saberoff" : "saber_off";
				const char *button = jaden ? "sound/jk3/interface/button1" : "sound/jk2/interface/button1";
				// newgame_first.menu has its own opening cue. A direct return
				// from a sibling page goes to the stationary difficulty row.
				menuSoundWorld->PlayShaderDirectly( first			 ? "sound/jk3/interface/transition"
													: leave			 ? off
													: back && !jaden ? off
													: back			 ? "sound/jk3/interface/esc"
																	 : button );
			}
			if ( selectRank ) {
				Session_CampaignRank( rank );
				return true;
			}
			if ( back ) {
				if ( stage ) {
					// character.menu opens newgame.menu again on Escape.
					Session_CampaignRank( 1 );
				}
				gui->HandleNamedEvent( stage ? "jkReturnRank" : "jkHide" );
				return true;
			}
			// saber.menu commits the saber draft before leaving for any sibling page.
			if ( stage == 2 ) {
				gui->SetStateString( "jk.action", "escape" );
				game->HandleMainMenuCommands( "jkCreation", gui );
			}
			if ( leave ) {
				gui->HandleNamedEvent( "jkQuitShow" );
				return true;
			}
			gui->HandleNamedEvent( "jkHide" );
			ReturnRetainedSinglePlayerHome( );
			OpenJediCampaignAction( route.c_str( ), jaden ? 3 : 2 );
			return true;
		}
		if ( jaden ) {
			if ( menuSoundWorld ) {
				const idStr action = gui->State( ).GetString( "jk.action" );
				const char *sound  = "sound/jk3/interface/button1";
				if ( stage == 1 && action == "part" ) {
					// character.menu deliberately uses the head cue for lower skins too.
					sound = gui->State( ).GetInt( "jk.tab" ) == 1 ? "sound/jk3/interface/choose_torso"
																  : "sound/jk3/interface/choose_head";
				} else if ( stage == 1 && action == "tint" ) {
					sound = "sound/jk3/interface/choose_color";
				} else if ( stage == 1 && action == "scroll" ) {
					sound = NULL;
				} else if ( stage == 2 ) {
					sound = action == "hilt"	? "jk3/saber_menu/choose_hilt"
							: action == "blade" ? "jk3/saber_menu/choose_blade"
							: action == "begin" ? NULL
												: "sound/jk3/interface/esc";
				}
				if ( sound ) {
					menuSoundWorld->PlayShaderDirectly( sound );
				}
			}
			gui->SetStateBool( "jk.ready", false );
			game->HandleMainMenuCommands( "jkCreation", gui );
			if ( !gui->State( ).GetBool( "jk.ready" ) ) {
				gui->StateChanged( common->GetPresentationTime( ) );
				return true;
			}
		}
		Session_CampaignRank( rank );
		// onDeactivate closes the campaign when the map actually takes
		// over. A refused start must leave the current Jedi page usable.
		StartNewGame( jaden ? "jk3/yavin1" : "jk2/kejim_post" );
		return true;
	}
	return false;
}

#include "Graphics.inl"

static void Session_OutcastVideoDraft( idUserInterface *gui, int row ) {
	const int				width	 = renderSystem->GetScreenWidth( );
	const int				height	 = renderSystem->GetScreenHeight( );
	const char			   *filter	 = cvarSystem->GetCVarString( "image_filter" );
	const jkx::videoDraft_t original = { 4,
										 jkx::SetupMode( width, height ),
										 cvarSystem->GetCVarBool( "r_fullscreen" ),
										 cvarSystem->GetCVarInteger( "image_picmip" ),
										 !idStr::Icmp( filter, "GL_LINEAR_MIPMAP_LINEAR" )	  ? 0
										 : !idStr::Icmp( filter, "GL_LINEAR_MIPMAP_NEAREST" ) ? 1
																							  : -1,
										 width,
										 height };
	jkx::videoDraft_t		draft	 = original;
	if ( row ) {
		draft.preset	 = gui->State( ).GetInt( "jk.vPreset" );
		draft.mode		 = gui->State( ).GetInt( "jk.vMode" );
		draft.fullscreen = gui->State( ).GetInt( "jk.vFull" );
		draft.picmip	 = gui->State( ).GetInt( "jk.vDetail" );
		draft.filter	 = gui->State( ).GetInt( "jk.vFilter" );
	}
	if ( row == 1 ) {
		if ( draft.Apply( original, cvarSystem ) ) {
			cmdSystem->BufferCommandText( CMD_EXEC_APPEND, "vid_restart\n" );
		}
	} else if ( row ) {
		const int direction = 1;
		switch ( row < 0 ? -row : row ) {
			case 17:
				draft.Preset( ( draft.preset + direction + 5 ) % 5 );
				break;
			case 19:
				draft.mode = jkx::NextVideoMode( draft.mode, false, direction );
				break;
			case 21:
				draft.fullscreen = !draft.fullscreen;
				break;
			case 23:
				draft.picmip = draft.picmip < 0 || draft.picmip > 3 ? 3 : ( draft.picmip - direction + 4 ) % 4;
				break;
			case 25:
				draft.filter = draft.filter <= 0 ? 1 : 0;
				break;
			default:
				return;
		}
		if ( row != 17 && row != -17 && row != 27 && row != -27 ) {
			draft.preset = 4;
		}
	}
	gui->SetStateInt( "jk.vPreset", draft.preset );
	gui->SetStateInt( "jk.vMode", draft.mode );
	gui->SetStateInt( "jk.vFull", draft.fullscreen );
	gui->SetStateInt( "jk.vDetail", draft.picmip );
	gui->SetStateInt( "jk.vFilter", draft.filter );
	gui->SetStateInt( "jk.vSync", cvarSystem->GetCVarInteger( "r_swapInterval" ) != 0 );
	gui->SetStateString( "jk.vSize", va( "%d x %d", width, height ) );
	gui->SetStateBool( "jk.dirty", row != 1 && draft.Changed( original ) );
}

static void Session_CampaignVideo( idUserInterface *gui, bool academy, int row ) {
	if ( academy ) {
		AcademyGraphicsDraft( gui, row );
	} else {
		Session_OutcastVideoDraft( gui, row );
	}
	gui->SetStateBool( "jk.mods", false );
	gui->SetStateBool( "jk.video", true );
	gui->SetStateBool( "jk.player", false );
	gui->SetStateBool( "jk.mix", false );
	gui->SetStateBool( "jk.options", false );
	gui->SetStateBool( "jk.video2", false );
}

static void Session_ResetCampaignSetup( idUserInterface *page ) {
	page->SetStateBool( "jk.arena", false );
	page->SetStateInt( "jk.setup", 0 );
	page->SetStateString( "jk.route", "" );
	page->SetStateBool( "jk.more", false );
	page->SetStateBool( "jk.driver", false );
	page->SetStateBool( "jk.defer", false );
	page->SetStateBool( "jk.confirm", false );
	AcademyGraphicsDraft( page, 0 );
	Session_CampaignVideo( page, false, 0 );
}
#endif
