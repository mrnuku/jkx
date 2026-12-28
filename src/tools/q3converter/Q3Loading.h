// Copyright (C) 2026 JKX
#pragma once
#include "../../idlib/Str.h"

namespace q3converter {
inline bool CampaignMessageReference( const char *text, idStr &package, idStr &reference ) {
	if ( !text || text[ 0 ] != '@' ) {
		return false;
	}
	const idStr name  = text + 1;
	const int	split = name.Find( '_' );
	if ( split <= 0 || split + 1 >= name.Length( ) ) {
		return false;
	}
	for ( int i = 0; i < name.Length( ); ++i ) {
		const char c = name[ i ];
		if ( !idStr::CharIsAlpha( c ) && !idStr::CharIsNumeric( c ) && c != '_' && c != '-' ) {
			return false;
		}
	}
	package	  = name.Left( split );
	reference = name.Mid( split + 1, name.Length( ) - split - 1 );
	return true;
}

inline bool CampaignMessageKey( idStr &decl, const char *language, const char *value ) {
	if ( !language || !value || !*value ) {
		return false;
	}
	for ( const char *c = language; *c; ++c ) {
		if ( !idStr::CharIsAlpha( *c ) ) {
			return false;
		}
	}
	// Declaration strings have no backslash escapes. Protect delimiters
	// and literal percent signs for the campaign loading screen decoder.
	idStr encoded;
	for ( const char *c = value; *c; ++c ) {
		switch ( *c ) {
			case '"':
				encoded += "%22";
				break;
			case '%':
				encoded += "%25";
				break;
			case '\n':
				encoded += "%0A";
				break;
			case '\r':
				encoded += "%0D";
				break;
			case '\t':
				encoded += "%09";
				break;
			default:
				if ( static_cast<unsigned char>( *c ) < 32 ) {
					return false;
				}
				encoded.Append( *c );
				break;
		}
	}
	decl += "\"loading_name";
	if ( *language ) {
		decl += "_";
		decl += language;
	}
	decl += "\" \"";
	decl += encoded;
	decl += "\"\n";
	return true;
}
} // namespace q3converter
