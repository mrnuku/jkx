// Copyright (C) 2026 JKX
// Both games use the in-game package. Academy names the player's
// death separately because Kyle can also die as a mission companion.
static bool ExportResults( assetSet_t &assets ) {
	const bool		   academy = outputNamespace.academy;
	const char *const  keys[]  = { "MISSIONFAILED", academy ? "MISSIONFAILED_PLAYER" : "MISSIONFAILED_KYLE",
								   "RELOADMISSION", "MISSIONCOMPLETION",
								   "SECRETAREAS",	"SECRETAREAS_OF",
								   "ENEMIESKILLED", "FAVORITEWEAPON",
								   "SHOTSFIRED",	"HITS",
								   "ACCURACY",		"FORCEUSE",
								   "HEAL",			"SPEED",
								   "PULL",			"PUSH",
								   "MINDTRICK",		"GRIP",
								   "LIGHTNING",		"LIGHTSABERUSE",
								   "THROWN",		"BLOCKS",
								   "LEGATTACKS",	"ARMATTACKS",
								   "BODYATTACKS",	"OTHERATTACKS" };
	constexpr int	   count   = sizeof( keys ) / sizeof( keys[ 0 ] );
	jk2ObjectiveText_t entries[ count ];
	if ( !academy && !ReadJK2ObjectiveText( assets, "strip/sp_ingame.sp", entries, keys, count ) ) {
		return false;
	}
	for ( int i = 0; i < jk2ObjectiveLanguageCount; ++i ) {
		const char *language = jk2ObjectiveLanguages[ i ].language;
		idDict		labels;
		if ( academy ) {
			if ( !idStr::Icmp( language, "british" ) || !idStr::Icmp( language, "italian" ) ) {
				continue;
			}
			if ( !ReadArenaTextTable( assets, language, "sp_ingame", labels ) ) {
				return false;
			}
		}
		idStr table;
		for ( int j = 0; j < ( academy ? 3 : count ); ++j ) {
			const idStr value = academy ? labels.GetString( keys[ j ] ) : entries[ j ].texts[ i ].c_str( );
			if ( value.IsEmpty( ) ) {
				if ( i == 0 ) {
					common->Warning( "Missing campaign result string %s", keys[ j ] );
					return false;
				}
				continue;
			}
			AppendJK2ObjectiveString( table, ( academy ? 91130400 : 90067100 ) + j, value );
		}
		if ( !table.IsEmpty( ) ) {
			const idStr name = va( "strings/%s_%s_results.lang", language, academy ? "jk3" : "jk2" );
			const idStr text = idStr( "{\n" ) + table + "}\n";
			if ( !PublishGeneratedFile( name, text.c_str( ), text.Length( ) ) ) {
				return false;
			}
		}
	}
	return true;
}
