// Copyright (C) 2026 JKX
// Keep the masked menu value out of command history and process-wide CVars.
// The deferred connect tears down the old session before it takes ownership.
void idAsyncClient::QueueJoinPassword( const netadr_t &address, const char *value ) {
	idCrypto::SecureZero( queuedPassword, sizeof( queuedPassword ) );
	queuedAddress = address;
	idStr::Copynz( queuedPassword, value, sizeof( queuedPassword ) );
}

// UI_DrawConnectScreen paints the challenge and connect phases in the
// opposite naming convention to Q4. Count requests, never rendered frames.
static void ConnectionProgress( idUserInterface *gui, const netadr_t &address, clientState_t state, const char *map,
								bool newEndpoint ) {
	if ( !gui ) {
		return;
	}
	if ( idStr::Icmp( gui->Name( ), "guis/menu/connect.rui" ) ) {
		if ( newEndpoint ) {
			gui->SetStateString(
				"status", va( common->GetLanguageDict( )->GetString( "#str_06749" ), Sys_NetAdrToString( address ) ) );
		}
		return;
	}
	const bool local = address.type == NA_LOOPBACK;
	if ( newEndpoint || state == CS_CONNECTED ) {
		gui->SetStateString( "status", "" );
	}
	if ( newEndpoint ) {
		// The same retained document can survive a package download,
		// address failover and an immediate reconnect.
		gui->SetStateBool( "connect.transfer", false );
		gui->SetStateBool( "transfer.cancelled", false );
		gui->SetStateInt( "transfer.stage", -1 );
		gui->SetStateInt( "connect.requests", 0 );
	}
	if ( map && *map ) {
		if ( !idStr::Icmpn( map, "jk3/", 4 ) || !idStr::Icmpn( map, "jk2/", 4 ) ) {
			gui->SetStateInt( "jk.bindTitle", map[ 2 ] == '3' ? 3 : 2 );
		}
	}
	const int first	   = gui->State( ).GetInt( "jk.bindTitle" ) == 3 ? 91211501 : 90071501;
	idStr	  endpoint = common->GetLanguageDict( )->GetString( va( "#str_%d", first + ( local ? 0 : 1 ) ) );
	endpoint.Replace( "%s", Sys_NetAdrToString( address ) );
	gui->SetStateString( "connect.endpoint", endpoint );
	if ( newEndpoint || state == CS_CONNECTED ) {
		idStr caption;
		if ( map && *map ) {
			caption = common->GetLanguageDict( )->GetString( va( "#str_%d", first + 5 ) );
			caption.Replace( "%s", map );
		}
		gui->SetStateString( "connect.map", caption );
	}
	idStr phase;
	if ( !local ) {
		const int request =
			gui->State( ).GetInt( "connect.requests" ) + ( !newEndpoint && state != CS_CONNECTED ? 1 : 0 );
		gui->SetStateInt( "connect.requests", request );
		const int offset = state == CS_CHALLENGING ? 2 : state == CS_CONNECTING ? 3 : 4;
		phase			 = common->GetLanguageDict( )->GetString( va( "#str_%d", first + offset ) );
		phase.Replace( "%i", va( "%d", request ) );
	}
	gui->SetStateString( "connect.phase", phase );
	gui->StateChanged( common->GetPresentationTime( ) );
}

static int ConnectionTitle( const idServerScan &servers, const netadr_t &address, const char *&map ) {
	for ( int i = 0; i < servers.Num( ); ++i ) {
		if ( AsyncClient_SameEndpoint( address, servers[ i ].adr ) &&
			 !idStr::Icmp( servers[ i ].serverInfo.GetString( "fs_game" ), "jkx" ) ) {
			map	  = servers[ i ].serverInfo.GetString( "si_map" );
			return servers[ i ].academyMap ? 3 : 2;
		}
	}
	return jkx::InstalledHomes( ).ForMode( jkx::PreferredHome( ), true ).title;
}

int idAsyncClient::GetPackageProgress( const backgroundDownload_t *download, idStr &name, idStr &map,
									   idStr &endpoint ) const {
	if ( download != &backgroundDownload || !dlList.Num( ) ) {
		return 0;
	}
	const char *level = NULL;
	const int	title = ConnectionTitle( serverList, serverAddress, level );
	name			  = dlList[ 0 ].filename;
	map				  = level ? level : "";
	endpoint		  = Sys_NetAdrToString( serverAddress );
	return title;
}

static idUserInterface *ConnectionMenu( const idServerScan &servers, const netadr_t &address ) {
#ifndef ID_DEDICATED
	if ( cvarSystem->GetCVarBool( "ui_retained" ) && !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) &&
		 !idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" ) ) {
		const char *map	  = NULL;
		const int	title = ConnectionTitle( servers, address, map );
		if ( title ) {
			idUserInterface *gui = sessLocal.FindRetainedGui( "guis/menu/connect.rui", true, false );
			if ( gui ) {
				gui->SetStateInt( "jk.bindTitle", title );
				ConnectionProgress( gui, address, CS_CHALLENGING, map, true );
				return gui;
			}
		}
	}
#endif
	idUserInterface *gui = uiManager->FindGui( "guis/netmenu.gui", true, false, true );
	ConnectionProgress( gui, address, CS_CHALLENGING, NULL, true );
	return gui;
}

static void ConnectionPureWait( bool arenaChange ) {
	session->MessageBox( MSG_ABORT, common->GetLanguageDict( )->GetString( arenaChange ? "#str_104317" : "#str_04317" ),
						 common->GetLanguageDict( )->GetString( arenaChange ? "#str_104318" : "#str_04318" ), false,
						 "pure_abort" );
}
