#pragma once

namespace jkx {
// Item_EnableShowViaCvar compares complete tokens. Academy's cvarSubString
// swaps the list and the test value, so t1_sour must not match t1_sour2.
constexpr bool MenuValueJK3SP( const char *list, const char *value ) {
	if ( !value || !*value ) {
		return false;
	}
	while ( list && *list ) {
		while ( *list && ( *list <= ' ' || *list == ';' ) ) {
			++list;
		}
		const char *test   = value;
		const bool	quoted = *list == '"';
		if ( quoted ) {
			++list;
		}
		bool match = true;
		while ( *list && ( quoted ? *list != '"' : *list > ' ' && *list != ';' ) ) {
			const char a = *list++;
			const char b = *test;
			if ( !b || ( a >= 'A' && a <= 'Z' ? a + 32 : a ) != ( b >= 'A' && b <= 'Z' ? b + 32 : b ) ) {
				match = false;
			}
			if ( b ) {
				++test;
			}
		}
		if ( quoted && *list ) {
			++list;
		}
		if ( match && !*test ) {
			return true;
		}
	}
	return false;
}
}
