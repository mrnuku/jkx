// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Preserve case in the case-insensitive native dictionary and keep the
// existing save keys. Each source character becomes two hex digits.
constexpr bool ScriptVariableKey( const char *name, char ( &encoded )[ 129 ] ) {
	const char hex[] = "0123456789abcdef";
	int		   count = 0;
	for ( ; name[ count ]; ++count ) {
		const unsigned char ch = name[ count ];
		if ( count == 64 || !( ( ch >= 'A' && ch <= 'Z' ) || ( ch >= 'a' && ch <= 'z' ) || ch == '_' ||
							   ( count && ch >= '0' && ch <= '9' ) ) ) {
			return false;
		}
		encoded[ 2 * count ]	 = hex[ ch >> 4 ];
		encoded[ 2 * count + 1 ] = hex[ ch & 15 ];
	}
	encoded[ 2 * count ] = 0;
	return count != 0;
}

// The property table spells SET_PARM1 through SET_PARM16 without
// padding. Reject numeric prefixes and partial names.
constexpr int ScriptParameterSlot( const char *suffix ) {
	if ( suffix[ 0 ] < '1' || suffix[ 0 ] > '9' ) {
		return 0;
	}
	if ( !suffix[ 1 ] ) {
		return suffix[ 0 ] - '0';
	}
	return suffix[ 0 ] == '1' && suffix[ 1 ] >= '0' && suffix[ 1 ] <= '6' && !suffix[ 2 ] ? 10 + suffix[ 1 ] - '0' : 0;
}

constexpr bool CanDeclareVariable( int existing ) {
	return existing <= 32;
}

} // namespace jkx
