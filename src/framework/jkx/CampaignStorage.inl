// Copyright (C) 2026 JKX
#ifndef ID_DEDICATED

bool idSessionLocal::AcceptCampaignSlot( const idStr &slot, ID_TIME_T stamp, int title, idDict &titles ) {
	// ReadSaveDirectory ignores invalid headers. Both campaigns use
	// the same profile here, so qualify each map once per scan.
	idStr map;
	if ( !Session_MenuReadSaveGameHeader( slot, NULL, &map ) ) {
		return false;
	}
	map = Session_ClassicMapKey( map );
	if ( !titles.FindKey( map ) ) {
		titles.Set( map, Session_ClassicMapTitle( map ) );
	}
	if ( idStr::Icmp( titles.GetString( map ), title == 3 ? "jk3" : "jk2" ) ) {
		return false;
	}
	const idStr token = Session_ClassicSlotStamp( slot, stamp );
	if ( token.IsEmpty( ) ) {
		return false;
	}
	classicMenu.slotStamps.Set( slot, token );
	return true;
}

bool idSessionLocal::TrackCampaignCheckpoint( bool classic, bool automatic, const idStr &slot, ID_TIME_T stamp,
											  int &resume ) {
	// Only loadAuto may use the newest checkpoint. Keep it outside
	// the selectable and deletable list, even for an empty browser.
	if ( classic && automatic ) {
		if ( classicMenu.checkpoint.IsEmpty( ) ) {
			classicMenu.checkpoint = slot;
		}
		return true;
	}
	if ( automatic && ( resume < 0 || stamp > retainedLoadTimes[ resume ] ) ) {
		resume = retainedLoadSlots.Num( );
	}
	return false;
}

void idSessionLocal::RestoreCampaignSlotFocus( idUserInterface *gui, int focusIndex ) {
	const bool classic = gui->State( ).GetInt( "jk.load" ) != 0;
	gui->HandleNamedEvent( focusIndex >= 0
							   ? va( classic ? "jkFocus%d" : "browserFocus%d", focusIndex - retainedLoadFirst )
						   : classic ? "jkFocusBack"
									 : "browserFocusRefresh" );
}

void idSessionLocal::PublishCampaignSlotStamp( idUserInterface *gui, int row, int index ) {
	// FEEDER_SAVEGAMES uses the save comment and local timestamp.
	// Keep the location available to the native browser and its sort.
	if ( !IsRetainedSavePage( gui ) && gui->State( ).GetInt( "jk.load" ) ) {
		idStr date;
		idStr time;
		if ( index < retainedLoadTimes.Num( ) ) {
			Session_RetainedSaveStamp( retainedLoadTimes[ index ], date, time );
			if ( !time.IsEmpty( ) ) {
				date += " ";
				date += time;
			}
		}
		gui->SetStateString( va( "jk.stamp%d", row ), date.c_str( ) );
	}
}

static idStr Session_CampaignShot( int title, const idStr &slot, const sessionMenuSaveDescription_t &description,
								   bool described, idStr &map ) {
	// UI_ALLMAPS_SELECTION uses a levelshot. Only Outcast prefers
	// the image captured when the player saved.
	idStr shot = title == 2 ? Session_RetainedSaveShot( slot, description, described, "" ) : idStr( );
	if ( Session_MenuReadSaveGameHeader( slot, NULL, &map ) ) {
		map = Session_ClassicMapKey( map );
		map.StripPath( );
		map.ToLower( );
	}
	if ( shot.IsEmpty( ) ) {
		const char *gameDir	 = title == 3 ? "jk3" : "jk2";
		const idStr material = va( "%s/controls/levelshots/%s", gameDir, map.c_str( ) );
		if ( !map.IsEmpty( ) && declManager->FindType( DECL_MATERIAL, material, false, false ) ) {
			shot = "q4-decl/" + material;
		} else {
			shot = va( "q4-decl/%s/controls/unknownmap", gameDir );
		}
	}
	return shot;
}

void idSessionLocal::PublishCampaignSlotDetails( idUserInterface *gui, int title, const idStr &map ) {
	if ( title == 2 || title == 3 ) {
		gui->SetStateString( "jk.map", map.c_str( ) );
	}
	if ( title == 2 ) {
		gui->SetStateString( "jk.comment", retainedLoadSelected >= 0 && retainedLoadSelected < retainedLoadNames.Num( )
											   ? retainedLoadNames[ retainedLoadSelected ].c_str( )
											   : "" );
	}
}

bool idSessionLocal::HandleClassicLoadRoute( idUserInterface *gui, const char *request ) {
	const int  title = gui->State( ).GetInt( "jk.load" );
	const bool back	 = !idStr::Icmp( request, "loadBack" );
	const bool start = !idStr::Icmp( request, "loadNewGame" );
	if ( ( back || start || !idStr::Icmp( request, "campaignMenu" ) ) && !mapSpawned && ( title == 2 || title == 3 ) &&
		 !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) &&
		 !idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" ) ) {
		const idStr route	= gui->State( ).GetString( "jk.route" );
		const bool	academy = title == 3;
		if ( !back && !start && route != "exit" && route != "controls" && route != "settings" ) {
			return true;
		}
		if ( menuSoundWorld ) {
			const char *off	   = academy ? "sound/jk3/weapons/saber/saberoff" : "saber_off";
			const char *button = academy ? "sound/jk3/interface/button1" : "sound/jk2/interface/button1";
			menuSoundWorld->PlayShaderDirectly( back && academy						 ? "sound/jk3/interface/esc"
												: !back && !start && route == "exit" ? off
																					 : button );
		}
		ReturnRetainedPage( );
		if ( guiRetainedHome && guiActive == guiMainMenu ) {
			if ( back || start || route == "exit" ) {
				OpenClassicCampaignPage( title, back ? "back" : start ? "new" : "exit" );
			} else if ( route == "controls" ) {
				OpenRetainedControlsRoute( );
				if ( guiActive && guiActive == guiRetainedControls ) {
					guiActive->SetStateInt( "jk.bindTitle", title );
					PublishRetainedControls( guiActive );
					guiActive->HandleNamedEvent( "jkBindings" );
				}
			} else {
				HandleRetainedSessionRequest( guiRetainedHome, "settings" );
				if ( retainedPagePending && retainedPagePending == guiRetainedSettingsPage ) {
					retainedPagePending->SetStateInt( "jk.setup", title );
					if ( title == 2 ) {
						game->HandleMainMenuCommands( "jkCampaign", retainedPagePending );
					}
				}
			}
		}
		return true;
	}
	return false;
}

bool idSessionLocal::AcceptCampaignLoad( idUserInterface *gui, int title, const idStr &slot ) {
	if ( !Session_ClassicSlotCurrent( slot, classicMenu.slotStamps ) ) {
		PublishRetainedLoadPage( gui, -1, "#str_231102" );
		return false;
	}
	if ( menuSoundWorld ) {
		menuSoundWorld->PlayShaderDirectly( title == 3 ? "sound/jk3/interface/button1"
													   : "sound/jk2/interface/button1" );
	}
	return true;
}

void idSessionLocal::SuggestRetainedCampaignSlot( idUserInterface *gui, int select ) {
	classicMenu.suggestion.Clear( );
	if ( select < 0 && mapSpawned && !IsMultiplayer( ) ) {
		classicMenu.suggestion = Session_CampaignSaveSuggestion( mapSpawnData.serverInfo.GetString( "si_map" ) );
		if ( !classicMenu.suggestion.IsEmpty( ) ) {
			gui->SetStateString( "save.name", classicMenu.suggestion.c_str( ) );
		}
	}
}

void idSessionLocal::AdvanceRetainedCampaignSlot( idUserInterface *gui, const char *name ) {
	// Raven picks a free number on each Save. The retained page stays open,
	// so advance its generated name only after the save actually appeared.
	if ( retainedLoadSelected >= 0 && !classicMenu.suggestion.IsEmpty( ) && !classicMenu.suggestion.Cmp( name ) ) {
		classicMenu.suggestion = Session_CampaignSaveSuggestion( mapSpawnData.serverInfo.GetString( "si_map" ) );
		gui->SetStateString( "save.name", classicMenu.suggestion.c_str( ) );
	} else {
		classicMenu.suggestion.Clear( );
	}
}

#endif

#ifndef ID_DEDICATED
static void Session_PublishResume( idUserInterface *gui, const idStr &checkpoint, int resume, int count ) {
	gui->SetStateInt( "jk.resume", checkpoint.IsEmpty( ) ? resume : count );
}
#endif
