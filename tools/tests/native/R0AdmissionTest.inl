// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/UserInfo.h"

static bool CheckR0Admission( ) {
	char candidate[ jkx::netNameBytesMP ];
	char again[ jkx::netNameBytesMP ];
	jkx::AlternateNameMP( "^1Kyle", 1, candidate );
	if ( strcmp( candidate, "^1Kyle_" ) ) {
		return false;
	}
	// A full name ending in underscores must eventually change even when
	// truncating for the first underscore reproduces the same name.
	const char *full = "________________________________";
	for ( int i = 2; i <= 64; ++i ) {
		char previous[ jkx::netNameBytesMP ];
		jkx::AlternateNameMP( full, i - 1, previous );
		jkx::AlternateNameMP( full, i, candidate );
		jkx::ClientCleanNameMP( candidate, again );
		if ( !strcmp( previous, candidate ) || strcmp( candidate, again ) || strlen( candidate ) > 32 ) {
			return false;
		}
	}
	jkx::AlternateNameMP( "^1^2abcdefghijklmnopqrstuvwxyzabc\xc3\xa9", 1, candidate );
	if ( strcmp( candidate, "^1^2abcdefghijklmnopqrstuvwxyzabc_" ) ) {
		return false;
	}
	jkx::ClientCleanNameMP( "^1^2abcdefghijklmnopqrstuvwxyzabc^3\xc3\xa9", candidate );
	if ( strcmp( candidate, "^1^2abcdefghijklmnopqrstuvwxyzabc" ) ) {
		return false;
	}
	jkx::AlternateNameMP( "01234567890123456789012345678901", 1, candidate );
	jkx::ClientCleanNameMP( candidate, again );
	return !MPModNameIsNumeric( candidate ) && !strcmp( candidate, again );
}
