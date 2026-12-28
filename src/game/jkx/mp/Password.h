// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CheckCvars recognizes exactly the empty and "none" sentinels. Do not
// trim spaces or fold case when testing a real password in ClientConnect.
constexpr bool PasswordRequiredMP( const char *configured ) {
	return configured && *configured &&
		   !( ( configured[ 0 ] == 'n' || configured[ 0 ] == 'N' ) &&
			  ( configured[ 1 ] == 'o' || configured[ 1 ] == 'O' ) &&
			  ( configured[ 2 ] == 'n' || configured[ 2 ] == 'N' ) &&
			  ( configured[ 3 ] == 'e' || configured[ 3 ] == 'E' ) && !configured[ 4 ] );
}

constexpr char PasswordCharacterMP( bool academy, char value ) {
	return academy && value == '%' ? '.' : value;
}

// The packet reader has already translated percent signs. Only Academy
// applies the same conversion to the configured value.
constexpr bool PasswordMatchesMP( bool academy, const char *configured, const char *supplied ) {
	if ( !PasswordRequiredMP( configured ) ) {
		return true;
	}
	if ( !supplied ) {
		return false;
	}
	while ( *configured ) {
		if ( PasswordCharacterMP( academy, *configured ) != *supplied ) {
			return false;
		}
		++configured;
		++supplied;
	}
	return !*supplied;
}
} // namespace jkx
