// Copyright (C) 2026 JKX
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

// Retail SP maps with no world message have no generated loading mapDef.
// In that case the requested map bank identifies the artwork before worldspawn.
inline bool Session_OutcastLoading( const char *title, const char *path, bool multiplayer ) {
	return !multiplayer && ( *title ? !idStr::Icmp( title, "jk2" ) : !idStr::Icmpn( path, "jk2/", 4 ) );
}

inline const char *Session_OutcastLevelshot( const char *map ) {
	// CG_DrawInformation reuses Kejim because Bespin Undercity has no shot.
	return !idStr::Icmp( map, "bespin_undercity" ) ? "kejim_post" : map;
}

inline bool Session_OutcastOpening( const char *map, bool restoring ) {
	return !restoring && !idStr::Icmp( map, "kejim_post" );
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

// The declaration wins over the bank for mixed and custom map paths.
inline bool Session_AcademyLoading( const char *title, const char *path ) {
	return *title ? !idStr::Icmp( title, "jk3" ) : !idStr::Icmpn( path, "jk3/", 4 );
}

// The transport shares Team DM with Siege and Duel with Power Duel.
// Use the converted gametype strings in each game's own order.
inline int Session_ArenaLoadMode( const char *type, bool academy, bool siege, bool powerDuel, int rules ) {
	const int base = academy ? 91209603 : 90069603;
	if ( academy && siege )
		return 91209609;
	if ( !idStr::Icmp( type, "DM" ) || !idStr::Icmp( type, "Deathmatch" ) )
		return base + ( rules == 1 || rules == 2 ? rules : 0 );
	if ( !idStr::Icmp( type, "Duel" ) || !idStr::Icmp( type, "Tourney" ) )
		return base + ( academy && powerDuel ? 4 : 3 );
	if ( !idStr::Icmp( type, "Team DM" ) )
		return academy ? 91209608 : 90069607;
	if ( !idStr::Icmp( type, "CTF" ) )
		return academy ? 91209610 : 90069609;
	return 0;
}

inline int Session_ArenaRule( const char *type, bool academy, bool special ) {
	if ( special ) {
		return 0;
	}
	if ( !idStr::Icmp( type, "DM" ) || !idStr::Icmp( type, "Deathmatch" ) ) {
		return academy ? 91205171 : 90000598;
	}
	if ( !idStr::Icmp( type, "Tourney" ) || !idStr::Icmp( type, "Duel" ) ) {
		return academy ? 91205176 : 90000603;
	}
	if ( !idStr::Icmp( type, "Team DM" ) ) {
		return academy ? 91205178 : 90000605;
	}
	if ( !idStr::Icmp( type, "CTF" ) ) {
		return academy ? 91205180 : 90000607;
	}
	return 0;
}

inline idStr Session_ReadableSize( int size ) {
	const int mb = 1024 * 1024;
	const int gb = 1024 * mb;
	if ( size > mb ) {
		const int unit = size > gb ? gb : mb;
		return va( "%d.%02d %s", size / unit, int( 100LL * ( size % unit ) / unit ), size > gb ? "GB" : "MB" );
	}
	return size > 1024 ? va( "%d KB", size / 1024 ) : va( "%d B", size );
}

// UI_DisplayDownloadInfo waits for a 4 KiB sample and a whole second.
inline int Session_TransferRate( int now, int elapsed ) {
	const int seconds = elapsed / 1000;
	return now >= 4096 && seconds > 0 ? now / seconds : 0;
}

inline int Session_TransferSeconds( int now, int total, int rate ) {
	if ( total <= 0 || rate <= 0 ) {
		return -1;
	}
	// Raven computes the consumed fraction in KiB to avoid overflow. Widen
	// the product and keep the original truncation at both divisions.
	const int duration = total / rate;
	const int unit	   = total >= 1024 ? 1024 : 1;
	return duration - int( ( int64( Min( now, total ) / unit ) * duration ) / ( total / unit ) );
}

inline idStr Session_TransferProgress( int now, int total, int elapsed ) {
	idStr line = Session_ReadableSize( now );
	if ( total > 0 ) {
		line += " / ";
		line += Session_ReadableSize( total );
	}
	// Both UI_DisplayDownloadInfo paths wait for a 4 KiB sample and a
	// whole second. Widen the products instead of overflowing on big PK4s.
	const int rate = Session_TransferRate( now, elapsed );
	if ( rate > 0 ) {
		line += " (";
		line += Session_ReadableSize( rate );
		line += "/s";
		if ( total > 0 ) {
			const int left = total > now ? ( total - now ) / rate : 0;
			line += va( " - %02d:%02d:%02d", left / 3600, left / 60 % 60, left % 60 );
		}
		line += ")";
	}
	return line;
}
