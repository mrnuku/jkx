// Copyright (C) 2026 JKX
static void Session_PaintTransfer( idUserInterface *gui, const char *name, int now, int total, int elapsed ) {
	const idLangDict *lang = common->GetLanguageDict( );
	const int		  rate = Session_TransferRate( now, elapsed );
	const int		  left = Session_TransferSeconds( now, total, rate );
	idStr			  file = name;
	if ( total > 0 ) {
		file += va( " (%d%%)", int( int64( Min( now, total ) ) * 100 / total ) );
	}
	idStr copied = "(";
	copied += Session_ReadableSize( now );
	if ( total > 0 ) {
		copied += " ";
		copied += lang->GetString( "#str_989953" );
		copied += " ";
		copied += Session_ReadableSize( total );
	}
	copied += " ";
	copied += lang->GetString( "#str_989954" );
	copied += ")";
	idStr time = lang->GetString( "#str_989956" );
	if ( left > 3600 ) {
		time = va( "%d %s %d %s", left / 3600, lang->GetString( "#str_989957" ), left / 60 % 60,
				   lang->GetString( "#str_989958" ) );
	} else if ( left > 60 ) {
		time = va( "%d %s %d %s", left / 60, lang->GetString( "#str_989958" ), left % 60,
				   lang->GetString( "#str_989955" ) );
	} else if ( left >= 0 ) {
		time = va( "%d %s", left, lang->GetString( "#str_989955" ) );
	}
	idStr bandwidth;
	if ( rate ) {
		bandwidth = Session_ReadableSize( rate );
		bandwidth += "/";
		bandwidth += lang->GetString( "#str_989955" );
	}
	gui->SetStateString( "transfer.file", file );
	gui->SetStateString( "transfer.bytes", copied );
	gui->SetStateString( "transfer.eta", time );
	gui->SetStateString( "transfer.rate", bandwidth );
	gui->StateChanged( common->GetPresentationTime( ) );
}

static bool Session_ClassicTransfer( backgroundDownload_t *bgl ) {
	// HandleDownloads supplies an open package file. The updater streams
	// independently and keeps the original progress presentation.
	return bgl && bgl->f && !idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) &&
		   !idStr::Icmp( cvarSystem->GetCVarString( "cg_hudStyle" ), "classic" );
}

bool idSessionLocal::BeginClassicTransfer( backgroundDownload_t *bgl, bool classic, idStr &package ) {
	bool transfer = false;
#ifndef ID_DEDICATED
	if ( classic && Session_RetainedScreensEnabled( ) ) {
		idStr	  level;
		idStr	  endpoint;
		const int game = idAsyncNetwork::client.GetPackageProgress( bgl, package, level, endpoint );
		if ( game ) {
			idUserInterface *page = FindRetainedGui( "guis/menu/connect.rui", true, false );
			if ( page && page != guiActive ) {
				guiMsg	 = page;
				transfer = true;
				guiMsg->SetStateBool( "connect.transfer", true );
				guiMsg->SetStateInt( "jk.bindTitle", game );
				guiMsg->SetStateString( "connect.phase", "" );
				guiMsg->SetStateString( "status", "" );
				const int base	 = game == 3 ? 91211500 : 90071500;
				idStr	  server = common->GetLanguageDict( )->GetString( va( "#str_%d", base + 2 ) );
				server.Replace( "%s", endpoint );
				guiMsg->SetStateString( "connect.endpoint", server );
				idStr caption;
				if ( !level.IsEmpty( ) ) {
					caption = common->GetLanguageDict( )->GetString( va( "#str_%d", base + 6 ) );
					caption.Replace( "%s", level );
				}
				guiMsg->SetStateString( "connect.map", caption );
				Session_PaintTransfer( guiMsg, package, 0, bgl->url.expectedSize, 0 );
			}
		}
	}
#endif
	return transfer;
}

void idSessionLocal::EndClassicTransfer( ) {
	guiMsg->SetStateBool( "connect.transfer", false );
	SelectMessageBox( false );
}

bool idSessionLocal::HandleClassicAbort( idUserInterface *gui, const char *request ) {
	if ( request && !idStr::Icmp( request, "connectAbort" ) ) {
		if ( gui && gui == guiActive && gui == guiMsg && gui->State( ).GetBool( "connect.transfer" ) ) {
			HandleMsgCommands( "stop" );
		} else if ( gui && gui == guiActive && guiHandle && !idStr::Icmp( gui->Name( ), "guis/menu/connect.rui" ) ) {
			( *guiHandle )( "abort" );
		}
		return true;
	}
	return false;
}
