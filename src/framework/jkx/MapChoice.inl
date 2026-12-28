// Copyright (C) 2026 JKX
static bool Session_ArenaMap( const idDict &dict ) {
	return dict.FindKey( "arenaOrder" ) != NULL;
}

static bool Session_ArenaSupports( const idDict *dict, const char *gameType ) {
	// The Raven frontend counts Team FFA with FFA. In particular,
	// Duel must not inherit the engine's full deathmatch list.
	if ( !idStr::Icmp( gameType, "Team DM" ) ) {
		return MapDeclSupports( dict, "DM" ) ||
			   ( MapDeclSupports( dict, "Siege" ) && MapDeclSupports( dict, "Team DM" ) );
	}
	return MapDeclSupports( dict, gameType );
}

static bool Session_DuelMap( const idDict &dict ) {
	return Session_ArenaMap( dict ) && dict.GetBool( "Duel" );
}

static bool Session_AllowMapFallback( ) {
	return idStr::Icmp( cvarSystem->GetCVarString( "fs_game" ), "jkx" ) != 0;
}
