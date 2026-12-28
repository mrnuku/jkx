// Copyright (C) 2026 JKX
// Academy asks for the password before connecting from a selected row.
// The modal runs GUI frames, so pin the endpoint and check it again before
// changing credentials. The normal server challenge still handles bad passes.
static bool Session_ConfirmServerJoin( const idStr &selected, bool entered = false ) {
	idServerScan &servers = idAsyncNetwork::client.serverList;
	bool		  needsPassword;
	if ( !servers.CheckJoinAddress( selected, needsPassword ) ) {
		return false;
	}
	if ( !needsPassword || entered ) {
		return true;
	}
	const idStr endpoint = selected;
	const char *password =
		session->MessageBox( MSG_PROMPT, common->GetLanguageDict( )->GetString( "#str_104321" ),
							 common->GetLanguageDict( )->GetString( "#str_200045" ), true, "passprompt_ok" );
	if ( !password || !*password || selected.Icmp( endpoint ) || !servers.CheckJoinAddress( endpoint, needsPassword ) ||
		 !needsPassword ) {
		return false;
	}
	cvarSystem->SetCVarString( "password", password );
	return true;
}
