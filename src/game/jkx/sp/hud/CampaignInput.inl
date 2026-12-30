// Copyright (C) 2026 JKX
// Both campaigns share the Classic overlay and session key routing.
// The tier menus, rewards and failure actions remain Academy decisions.
static bool CampaignDatapad( const idPlayer &player ) {
	return player.objectiveSystemOpen && player.objectiveSystem && jkxClassicHud::ClassicHudActive( ) &&
		   cvarSystem->GetCVarBool( "ui_retained" ) && cvarSystem->GetCVarInteger( "ui_hudLayout" ) != 0;
}

static void CloseCampaignOverlay( idPlayer &player ) {
	if ( CampaignDatapad( player ) ) {
		player.ToggleObjectives( );
	}
	if ( jkx::CampaignSaberMenu( ) ) {
		jkx::CloseForceMenuMP( );
	}
	ui_campaignMenu.SetBool( false );
}

// CL_GenericMenu_f routes to the named ingame page. Use existing state
// only: a console request never grants a story reward or completes a map.
void jkxCampaign::OpenNamed( const idCmdArgs &args ) {
	idPlayer			  *player = gameLocal.GetLocalPlayer( );
	const jkx::gameTitle_t title  = gameLocal.CampaignTitle( );
	if ( !player || title == jkx::TITLE_UNSET || gameLocal.inCinematic || gameLocal.GetCamera( ) ||
		 !player->CanChangeCampaignMap( ) || args.Argc( ) != 2 ) {
		return;
	}
	const char *name	= args.Argv( 1 );
	idDict	   &state	= player->spawnArgs;
	const int	page	= state.GetInt( "selection_page" );
	const bool	academy = title == jkx::GAME_JK3;
	if ( state.GetInt( "selection_reward" ) || state.GetBool( "selection_committed" ) ) {
		return;
	}
	if ( page ) {
		if ( ( page == FORCE && !idStr::Icmp( name, "ingameForceHelp" ) ) ||
			 ( page == WEAPONS && !idStr::Icmp( name, "ingameWpnSelectHelp" ) ) ) {
			PushHelp( state );
		}
		return;
	}
	if ( academy && !idStr::Icmp( name, "characterMenu" ) ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, "forceMenu character" );
		return;
	}
	if ( !idStr::Icmp( name, "ingameSetupMenu" ) && jkxClassicHud::ClassicHudActive( ) ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, "classicControls setup" );
		return;
	}
	if ( !idStr::Icmp( name, "ingameControlsMenu" ) ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, "classicControls open" );
		return;
	}
	const bool save = !idStr::Icmp( name, "ingamesavemenu" );
	if ( save || !idStr::Icmp( name, "ingameloadmenu" ) ) {
		if ( player->health > 0 && cvarSystem->GetCVarBool( "ui_retained" ) &&
			 !cvarSystem->GetCVarInteger( "ui_classicControls" ) ) {
			CloseCampaignOverlay( *player );
			if ( jkxClassicHud::ClassicHudActive( ) ) {
				cmdSystem->BufferCommandText( CMD_EXEC_APPEND,
											  save ? "classicControls save\n" : "classicControls load\n" );
			} else {
				cmdSystem->BufferCommandText( CMD_EXEC_APPEND,
											  save ? "classicStorage save\n" : "classicStorage load\n" );
			}
		}
		return;
	}
	static const char *const pages[] = { "datapadMissionMenu", "datapadWeaponsMenu", "datapadInventoryMenu",
										 "datapadForcePowersMenu", "datapadMovesMenu" };
	for ( int i = 0; i < 5; ++i ) {
		if ( idStr::Icmp( name, pages[ i ] ) || ( i == 2 && academy ) || ( i == 4 && !academy ) ) {
			continue;
		}
		if ( !jkxClassicHud::ClassicHudActive( ) || !player->objectiveSystem ||
			 !cvarSystem->GetCVarBool( "ui_retained" ) || !cvarSystem->GetCVarInteger( "ui_hudLayout" ) ||
			 jkx::CampaignSaberMenu( ) ) {
			return;
		}
		if ( !player->objectiveSystemOpen ) {
			player->ToggleObjectives( );
		}
		if ( player->objectiveSystemOpen ) {
			const int target = i == 4 ? 2 : i;
			if ( player->objectiveSystem->GetStateInt( "datapad_page" ) != target ) {
				jkxDatapad::UpdateDatapadSelection( *player, target, 0 );
			}
			ui_campaignMenu.SetBool( true );
		}
		return;
	}
	if ( !academy ) {
		return;
	}
	if ( !idStr::Icmp( name, "saberMenu" ) ) {
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, "saberMenu create" );
		return;
	}
	const int story = state.GetInt( "tier_storyinfo" );
	if ( !idStr::Icmp( name, "ingameGotoTier" ) || !idStr::Icmp( name, "ingameMissionSelect" ) ||
		 !idStr::Icmp( name, "ingameWpnSelect" ) ||
		 ( story > 0 && story <= 18 && !idStr::Icmp( name, va( "ingameMissionSelect%d", ( story - 1 ) / 6 + 1 ) ) ) ) {
		idDict request;
		request.Set( "nextMap", va( "+%s", name ) );
		request.SetInt( "weapon_menu", state.GetInt( "weapon_menu" ) );
		Open( *player, request );
	}
}

void jkxCampaign::MenuKey( const idCmdArgs &args ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || gameLocal.isMultiplayer || !ui_campaignMenu.GetBool( ) ||
		 ( player->health <= 0 && !OwnsFailure( *player ) ) ) {
		return;
	}
	const char *key		   = args.Argv( 1 );
	const bool	cancel	   = !idStr::Icmp( key, "cancel" );
	const bool	tab		   = !idStr::Icmp( key, "tab" );
	const bool	enter	   = !idStr::Icmp( key, "enter" );
	const int	vertical   = !idStr::Icmp( key, "up" ) ? 1 : !idStr::Icmp( key, "down" ) ? -1 : 0;
	const int	horizontal = !idStr::Icmp( key, "right" ) ? 1 : !idStr::Icmp( key, "left" ) ? -1 : 0;
	if ( OwnsFailure( *player ) && !player->spawnArgs.GetBool( "missionFailedRetry" ) ) {
		if ( player->spawnArgs.GetBool( "missionFailedOpen" ) && !gameLocal.inCinematic && !gameLocal.GetCamera( ) &&
			 !gameLocal.IsPresentationMenuPaused( ) ) {
			FailureActionJK3( *player,
							  tab || !idStr::Icmp( key, "wheeldown" ) ? 1
							  : !idStr::Icmp( key, "wheelup" )		  ? -1
																	  : -vertical,
							  enter );
		}
		return;
	}
	if ( player->spawnArgs.GetInt( "selection_page" ) ) {
		if ( ScrollInput( player->spawnArgs, key ) || !( vertical || horizontal || enter || cancel || tab ) ) {
			return;
		}
		// In the authored tier pages onESC is empty. Force and weapon
		// selection only play a cue. Back remains a separate button action.
		if ( cancel ) {
			const int page = player->spawnArgs.GetInt( "selection_page" );
			if ( player->spawnArgs.GetBool( "selection_help" ) ) {
				PopHelp( player->spawnArgs, page );
			} else if ( page == FORCE || page == WEAPONS ) {
				const idSoundShader *cue = declManager->FindSound( "sound/jk3/interface/menuroam", false );
				if ( cue ) {
					player->StartSoundShader( cue, SND_CHANNEL_ITEM, 0, false, NULL );
				}
			}
			return;
		}
		usercmd_t input	  = { };
		input.forwardmove = tab ? -127 : vertical * 127;
		input.rightmove	  = horizontal * 127;
		input.buttons	  = enter ? BUTTON_USE : 0;
		SelectionInput( *player, input, true, tab );
	} else if ( CampaignDatapad( *player ) ) {
		// The retained menu consumes these keys before the weapon-cycle
		// bindings reach ScrollObjectives. Use the same inventory and page.
		const int wheel = !idStr::Icmp( key, "wheelup" ) ? -1 : !idStr::Icmp( key, "wheeldown" ) ? 1 : 0;
		if ( wheel ) {
			player->ScrollObjectives( wheel );
			return;
		}
		if ( !player->objectiveSystem->GetStateInt( "datapad_page" ) ) {
			const int first = player->objectiveSystem->GetStateInt( "mission_first" );
			const int last	= player->objectiveSystem->GetStateInt( "mission_last" );
			if ( !idStr::Icmp( key, "home" ) || !idStr::Icmp( key, "end" ) ) {
				player->ScrollObjectives( !idStr::Icmp( key, "home" ) ? -first : last - first );
				return;
			}
			if ( !idStr::Icmp( key, "pgup" ) || !idStr::Icmp( key, "pgdn" ) ) {
				player->ScrollObjectives( !idStr::Icmp( key, "pgup" ) ? -3 : 3 );
				return;
			}
		}
		if ( tab && jkx::DatapadToggleSP( common->BindingFromKey( "TAB" ) ) ) {
			return;
		}
		jkxDatapad::MenuKey( *player, horizontal, tab ? -1 : vertical, enter, cancel, tab );
	}
}

void jkxCampaign::Shutdown( ) {
	CloseMissionMenu( );
	ResetCampaignScroll( );
	ui_campaignMenu.SetBool( false );
	FreePortrait( );
}
