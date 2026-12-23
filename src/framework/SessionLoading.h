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
