// Copyright (C) 2026 JKX
// The outgoing game's identity is still available before InitGame clears
// the connection. Pure servers already display a cancellable wait box.
bool idSessionLocal::NotifyArenaMapChange( bool inGame, bool deferred, int current, int incoming, bool pureWait ) {
	if ( !mapSpawned || IsDedicatedServer( ) ) {
		return false;
	}
	idDict		  mapDecl;
	const idDict &info = mapSpawnData.serverInfo;
	if ( !Session_GetMapDeclDict( info.GetString( "si_map" ), info.GetString( "si_entityFilter" ), mapDecl ) ||
		 !Session_ArenaMapChange( mapDecl.GetString( "title" ), inGame, deferred, current, incoming ) ) {
		return false;
	}
	if ( !pureWait && !insideUpdateScreen && !insideExecuteMapChange && guiMsg && guiActive != guiMsg ) {
		MessageBox( MSG_INFO, common->GetLanguageDict( )->GetString( "#str_104318" ),
					common->GetLanguageDict( )->GetString( "#str_104317" ) );
		if ( guiActive == guiMsg ) {
			UpdateScreen( true );
			StopBox( );
		}
	}
	return true;
}

static bool Session_ClassicLevelName( const idDict *mapDef, const char *levelName, idStr &loadingLevelName ) {
	if ( mapDef->GetBool( "jkx_campaign_message" ) ) {
		// CG_DrawInformation quotes the world message. The converter
		// resolves @ references in the source title's language packages.
		const char *language = cvarSystem->GetCVarString( "sys_lang" );
		const char *message	 = mapDef->GetString( va( "loading_name_%s", language ), levelName );
		loadingLevelName	 = Session_CampaignLoadingName( message );
		return true;
	}
	return false;
}

static const char *Session_ClassicLoadingDocument( const idDict *mapDef, const char *path, bool multiplayer ) {
	if ( idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ||
		 idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" ) ) {
		return NULL;
	}
	const char *title = mapDef ? mapDef->GetString( "jkx_campaign_title" ) : "";
	return Session_OutcastLoading( title, path, multiplayer ) ? "guis/menu/outcast_loading.rui" : NULL;
}

static bool Session_ClassicPreview( const idDict *mapDef, bool multiplayer, bool restoring ) {
	return mapDef && Session_UseSavePreview( mapDef->GetString( "jkx_campaign_title" ), multiplayer, restoring );
}

static idStr Session_OutcastBackground( const char *map ) {
	const idStr		  shot	   = idStr( "jk2/controls/levelshots/" ) + Session_OutcastLevelshot( map );
	const idMaterial *material = declManager->FindMaterial( shot, false );
	return material && !material->TestMaterialFlag( MF_DEFAULTED ) ? shot : idStr( "jk2/controls/unknownmap" );
}

static void Session_PublishOutcastLoading( idUserInterface &gui, const char *map, bool restoring,
										   const idStr &background, const char *message ) {
	gui.SetStateString( "jk.shot", va( "q4-decl/%s", background.c_str( ) ) );
	gui.SetStateString( "jk.message", message );
	gui.SetStateBool( "classic_opening", Session_OutcastOpening( map, restoring ) );
	gui.SetStateBool( "classic_continue", false );
	gui.SetStateString( "classic_load", "" );
}

void idSessionLocal::PublishClassicLoading( const idDict *mapDef, const char *spawnMapPath, const char *stripped,
											bool isMultiplayerLoad ) {
	const char *arena	= isMultiplayerLoad && mapDef ? mapDef->GetString( "title" ) : "";
	const bool	opening = Session_AcademyOpening( spawnMapPath, isMultiplayerLoad, loadingSaveGame && savegameFile );
	const bool campaign = !isMultiplayerLoad &&
						  ( opening || ( mapDef && !idStr::Icmp( mapDef->GetString( "jkx_campaign_title" ), "jk3" ) ) ||
							!idStr::Icmpn( spawnMapPath, "jk3/", 4 ) );
	guiLoading->SetStateBool( "classic_campaign", campaign );
	guiLoading->SetStateString( "classic_map", stripped );
	guiLoading->SetStateBool( "classic_siege", isMultiplayerLoad && mapDef && mapDef->GetBool( "siege" ) );
	guiLoading->SetStateString( "classic_load", campaign ? "jk3"
												: ( !idStr::Icmp( arena, "jk2" ) || !idStr::Icmp( arena, "jk3" ) )
													? arena
													: "" );
	guiLoading->SetStateBool( "classic_opening", opening );
	guiLoading->SetStateBool( "classic_continue", false );
}
