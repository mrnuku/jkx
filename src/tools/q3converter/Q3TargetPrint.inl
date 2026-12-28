// Copyright (C) 2026 JKX
bool ReadAcademyTargetPrint( assetSet_t &assets, arena_t &arena ) {
	static_assert( sizeof( languages ) / sizeof( languages[ 0 ] ) == sizeof( arena.notices ) / sizeof( arena.notices[ 0 ] ) );
	int index = 0;
	for ( const char *language : languages ) {
		idDict values;
		if ( !StringTable( assets, language, "siege", values, academyTargetKeys, academyTargetCount ) ) {
			return false;
		}
		arenaNotice_t &notice = arena.notices[ index++ ];
		notice.file = va( "strings/%s_jk3mp_targets.lang", language );
		notice.text = "{\n";
		for ( int i = 0; i < academyTargetCount; ++i ) {
			if ( !AddString( notice.text, academyTargetBase + i, values.GetString( academyTargetKeys[ i ] ) ) ) {
				common->Warning( "jkxQ3Convert: missing %s target_print reference @SIEGE_%s", language, academyTargetKeys[ i ] );
				return false;
			}
		}
		notice.text += "}\n";
	}
	return true;
}
