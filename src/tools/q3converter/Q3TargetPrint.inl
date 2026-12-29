// Copyright (C) 2026 JKX
bool ExportAcademyTargetPrint( assetSet_t &assets ) {
	for ( const char *language : languages ) {
		idDict values;
		if ( !StringTable( assets, language, "siege", values, academyTargetKeys, academyTargetCount ) ) {
			return false;
		}
		idStr text = "{\n";
		for ( int i = 0; i < academyTargetCount; ++i ) {
			if ( !AddString( text, academyTargetBase + i, values.GetString( academyTargetKeys[ i ] ) ) ) {
				common->Warning( "jkxQ3Convert: missing %s target_print reference @SIEGE_%s", language, academyTargetKeys[ i ] );
				return false;
			}
		}
		text += "}\n";
		if ( !WriteText( va( "strings/%s_jk3mp_targets.lang", language ), text ) ) {
			return false;
		}
	}
	return true;
}
