// Copyright (C) 2026 JKX
#include "AddressFilter.h"
#include "../../mp/Moderation.h"

namespace jkx {

static idCVar g_filterBan( "g_filterBan", "1", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
						   "nonzero denies matching addresses, zero admits only matching addresses" );
static idCVar g_banIPs( "g_banIPs", "", CVAR_GAME | CVAR_ARCHIVE, "arena IPv4 filters managed by addip and removeip" );

static addressListMP_t ipFilters;
static idStr archivedFilters;

// The game module outlives a map. Restore on first use and after a config
// change without appending the same archived filters on every map load.
static void ProcessIPBansMP( ) {
	const char *text = g_banIPs.GetString( );
	if ( archivedFilters == text ) {
		return;
	}
	archivedFilters = text;
	ipFilters.count = 0;
	while ( *text ) {
		text += strspn( text, " \t" );
		const int length = int( strcspn( text, " \t" ) );
		if ( !length ) {
			break;
		}
		const idStr token( text, 0, length );
		addressFilterMP_t filter;
		if ( !StringToFilterMP( token, filter ) || filter.compare == addressListMP_t::unused ) {
			gameLocal.Warning( "Bad address in g_banIPs: %s", token.c_str( ) );
		} else if ( !ipFilters.Add( filter ) ) {
			gameLocal.Warning( "IP filter list is full" );
			break;
		}
		text += length;
	}
}

static void UpdateIPBansMP( ) {
	archivedFilters.Clear( );
	for ( int i = 0; i < ipFilters.count; ++i ) {
		const unsigned ip = ipFilters.entries[ i ].compare;
		if ( ip == addressListMP_t::unused ) {
			continue;
		}
		const char *entry = va( "%u.%u.%u.%u ", ip >> 24, ( ip >> 16 ) & 255, ( ip >> 8 ) & 255, ip & 255 );
		// Respect MAX_INFO_STRING without saving a partial address that
		// would silently expand into a different subnet on the next load.
		if ( archivedFilters.Length( ) + int( strlen( entry ) ) >= 1024 ) {
			gameLocal.Warning( "g_banIPs is full. Remaining IP filters are active for this session only." );
			break;
		}
		archivedFilters += entry;
	}
	g_banIPs.SetString( archivedFilters );
}

bool FilterPacketMP( const char *from ) {
	if ( !ArenaCommandsMP( ) ) {
		return false;
	}
	ProcessIPBansMP( );
	return ipFilters.Denies( from, g_filterBan.GetInteger( ) != 0 );
}

static void AddressCommandMP( const idCmdArgs &args ) {
	if ( !gameLocal.isServer || !ArenaCommandsMP( ) ) {
		return;
	}
	ProcessIPBansMP( );
	const char *command = args.Argv( 0 );
	if ( !idStr::Icmp( command, "listip" ) ) {
		gameLocal.Printf( "g_banIPs = \"%s\"\n", g_banIPs.GetString( ) );
		return;
	}
	// The ordinary command lexer rejects the three-octet subnet form.
	mpModWords_t words;
	const char *raw = cvarSystem->GetCVarString( "cmd_rawText" );
	const char *text = args.Argv( 1 );
	if ( *raw == '/' || *raw == '\\' ) {
		++raw;
	}
	if ( !strchr( raw, '$' ) && MPModSplitWords( raw, words ) && words.count >= 2 &&
		 !idStr::Icmp( words.word[ 0 ], command ) ) {
		text = words.word[ 1 ];
	}
	if ( !*text ) {
		gameLocal.Printf( "Usage: %s <ip-mask>\n", command );
		return;
	}
	addressFilterMP_t filter;
	if ( !StringToFilterMP( text, filter ) || filter.compare == addressListMP_t::unused ) {
		gameLocal.Printf( "Bad filter address: %s\n", text );
		return;
	}
	if ( !idStr::Icmp( command, "removeip" ) ) {
		if ( !ipFilters.Remove( filter ) ) {
			gameLocal.Printf( "Didn't find %s.\n", text );
			return;
		}
		gameLocal.Printf( "Removed.\n" );
	} else if ( !ipFilters.Add( filter ) ) {
		gameLocal.Printf( "IP filter list is full\n" );
		return;
	}
	UpdateIPBansMP( );
}

} // namespace jkx
