// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// UI_SaveForceTemplate writes a single rank, side and eighteen power digits, followed by LF.
constexpr bool ValidForceTemplate( const char *text, int length ) {
	if ( !text || length < 22 || length > 24 || text[ 0 ] < '0' || text[ 0 ] > '7' || text[ 1 ] != '-' ||
		 ( text[ 2 ] != '1' && text[ 2 ] != '2' ) || text[ 3 ] != '-' ) {
		return false;
	}
	for ( int i = 4; i < 22; ++i ) {
		if ( text[ i ] < '0' || text[ i ] > '3' ) {
			return false;
		}
	}
	return length == 22 || ( length == 23 && text[ 22 ] == '\n' ) ||
		   ( length == 24 && text[ 22 ] == '\r' && text[ 23 ] == '\n' );
}

constexpr bool ForceTemplateName( const char *name ) {
	if ( !name || !*name ) {
		return false;
	}
	for ( int i = 0; name[ i ]; ++i ) {
		const char c = name[ i ];
		if ( i >= 48 || !( ( c >= 'A' && c <= 'Z' ) || ( c >= 'a' && c <= 'z' ) || ( c >= '0' && c <= '9' ) ||
						   c == '_' || c == '-' ) ) {
			return false;
		}
	}
	return true;
}

static_assert( ValidForceTemplate( "7-2-000000000000000000\r\n", 24 ) );
static_assert( !ValidForceTemplate( "7-1-000000000000000004", 22 ) );
static_assert( !ValidForceTemplate( "7-0-000000000000000000", 22 ) );
static_assert( !ForceTemplateName( "../config" ) && ForceTemplateName( "duel-2" ) );
}
