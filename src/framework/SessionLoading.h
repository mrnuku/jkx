#pragma once

// A deferred GAMEINIT finishes the initial connection. Only the next
// distinct game on an already playing arena client replaces gameplay.
inline bool Session_ArenaMapChange( const char *title, bool inGame, bool deferred, int current, int incoming ) {
	return inGame && !deferred && current != incoming &&
		   ( !idStr::Icmp( title, "jk2" ) || !idStr::Icmp( title, "jk3" ) );
}

inline bool Session_UseSavePreview( const char *campaignTitle, bool multiplayer, bool restoring ) {
	return restoring && !multiplayer && !idStr::Icmp( campaignTitle, "jk2" );
}

// Map declarations disable C-style escapes. Decode only the campaign
// message alphabet, with percent last so a literal "%22" stays literal.
inline idStr Session_CampaignLoadingName( const char *message ) {
	idStr text = message;
	text.Replace( "%22", "\"" );
	text.Replace( "%0A", "\n" );
	text.Replace( "%0D", "\r" );
	text.Replace( "%09", "\t" );
	text.Replace( "%25", "%" );
	return idStr( "\"" ) + text + "\"";
}

// CG_DrawInformation reserves the opening card for new Academy games.
// Full saves must use the normal loading screen even on the first map.
inline bool Session_AcademyOpening( const char *map, bool multiplayer, bool restoring ) {
	return !multiplayer && !restoring && ( !idStr::Icmp( map, "jk3/yavin1" ) || !idStr::Icmp( map, "jk3/demo" ) );
}

inline float Session_LoadTickWidth( float fraction ) {
	return fraction <= 0 ? 0 : fraction >= 1 ? 360 : 360 * fraction;
}
