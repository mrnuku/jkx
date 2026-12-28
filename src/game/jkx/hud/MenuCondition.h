// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr char MenuLower( char c ) {
	return c >= 'A' && c <= 'Z' ? c + 'a' - 'A' : c;
}

constexpr bool MenuEqual( const char *a, const char *b ) {
	if ( !a || !b ) {
		return false;
	}
	while ( *a && MenuLower( *a ) == MenuLower( *b ) ) {
		++a;
		++b;
	}
	return !*a && !*b;
}

// Menu_GetMatchingItemByNumber walks the original order. Test each item
// once even when both its name and group match the command.
constexpr bool MenuMatches( const char *name, const char *group, const char *target ) {
	return target && *target && ( MenuEqual( name, target ) || MenuEqual( group, target ) );
}

constexpr bool MenuToken( const char *&list, const char *&begin, const char *&end ) {
	while ( list && *list ) {
		while ( *list && ( *list <= ' ' || *list == ';' ) ) {
			++list;
		}
		if ( !*list ) {
			break;
		}
		const bool quoted = *list == '"';
		if ( quoted ) {
			++list;
		}
		begin = list;
		while ( *list && ( quoted ? *list != '"' : *list > ' ' && *list != ';' ) ) {
			++list;
		}
		end = list;
		if ( quoted && *list ) {
			++list;
		}
		if ( end - begin != 1 || *begin != ';' ) {
			return true;
		}
	}
	return false;
}

constexpr bool MenuHasToken( const char *list, const char *value, const char *limit ) {
	const char *begin = nullptr;
	const char *end	  = nullptr;
	while ( MenuToken( list, begin, end ) ) {
		const char *test = value;
		while ( begin < end && test != limit && *test && MenuLower( *begin ) == MenuLower( *test ) ) {
			++begin;
			++test;
		}
		if ( begin == end && ( test == limit || !*test ) ) {
			return true;
		}
	}
	return false;
}

constexpr bool MenuValue( const char *list, const char *value ) {
	return value && *value && MenuHasToken( list, value, nullptr );
}

// Item_EnableShowViaCvar defaults to enabled without a clause. For
// cvarSubString the first authored value is the needle, and the cvar
// contains the list. A completed t1_sour2 must never match t1_sour.
constexpr bool MenuCondition( const char *list, const char *value, bool positive, bool substring = false ) {
	if ( !list || !*list ) {
		return true;
	}
	if ( !substring ) {
		return positive == MenuValue( list, value );
	}
	const char *begin = nullptr;
	const char *end	  = nullptr;
	return positive == ( MenuToken( list, begin, end ) && MenuHasToken( value, begin, end ) );
}
}
