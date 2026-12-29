// Copyright (C) 2026 JKX
// A direct launch, restore or server rotation can bypass the front end.
// Commit its return destination only after the new world is ready.
static void Session_RememberMapHome( const idStr &map, const idStr &filter, bool multiplayer ) {
	if ( idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) ) {
		return;
	}
	const idDict *world = gameEdit ? gameEdit->EntityGetSpawnArgs( gameEdit->FindEntity( "world" ) ) : NULL;
	const char	 *title =
		world && !idStr::Icmp( world->GetString( "classname" ), "worldspawn" ) ? world->GetString( "title" ) : "";
	idDict declaration;
	if ( !*title && Session_GetMapDeclDict( map, filter, declaration ) ) {
		title = declaration.GetString( multiplayer ? "title" : "jkx_campaign_title" );
	}
	if ( !idStr::Icmp( title, "jk2" ) ) {
		jkx::RememberHome( { 2, multiplayer } );
	} else if ( !idStr::Icmp( title, "jk3" ) ) {
		jkx::RememberHome( { 3, multiplayer } );
	}
}
