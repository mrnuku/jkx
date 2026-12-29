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
	const char *title	= mapDef ? mapDef->GetString( multiplayer ? "title" : "jkx_campaign_title" ) : "";
	const bool	academy = Session_AcademyLoading( title, path );
	if ( multiplayer ) {
		return academy || ( *title ? !idStr::Icmp( title, "jk2" ) : !idStr::Icmpn( path, "jk2/", 4 ) )
				   ? "guis/menu/arena_loading.rui"
				   : NULL;
	}
	if ( academy ) {
		return "guis/menu/academy_loading.rui";
	}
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
}

void idSessionLocal::PublishClassicLoading( const idDict *mapDef, const char *spawnMapPath, const char *stripped,
											bool isMultiplayerLoad ) {
	guiLoading->SetStateBool( "classic_continue", false );
	if ( isMultiplayerLoad ) {
		const bool academy = Session_AcademyLoading( mapDef ? mapDef->GetString( "title" ) : "", spawnMapPath );
		PublishArenaLoad( *guiLoading, mapSpawnData.serverInfo, stripped, academy,
						  academy && mapDef && mapDef->GetBool( "siege" ) );
		return;
	}
	guiLoading->SetStateBool( "classic_opening",
							  Session_AcademyOpening( spawnMapPath, false, loadingSaveGame && savegameFile ) );
	guiLoading->SetStateString( "jk.message", mapDef && mapDef->GetBool( "jkx_campaign_message" )
												  ? guiLoading->GetStateString( "loading_levelname" )
												  : "" );
	PublishCampaignLoad( *guiLoading, stripped, mapSpawnData.persistentPlayerInfo[ 0 ] );
}
