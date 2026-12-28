// Copyright (C) 2026 JKX
#include "Q3Skeletal.h"
#include "Q3RavenGroup.h"
#include "../../idlib/Lexer.h"

namespace q3converter {
namespace {

constexpr int MAX_RAVEN_TEXT_BYTES	 = 1024 * 1024;
constexpr int MAX_RAVEN_SKIN_ENTRIES = 1024;
constexpr int RAVEN_TEXT_FLAGS = LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS;

bool ValidRavenText( const unsigned char *data, int length ) {
	return data != NULL && length > 0 && length <= MAX_RAVEN_TEXT_BYTES && memchr( data, 0, length ) == NULL;
}

// Frame one line at a time. Some animation.cfg rows carry metadata unrelated
// to the requested clip. A malformed matching row must never borrow tokens
// from the next row. idLexer needs a NUL beyond the length it borrows.
bool NextRavenRow( const unsigned char *&cursor, const unsigned char *end, idList<char> &row ) {
	if ( cursor == end ) {
		return false;
	}
	const unsigned char *newline = static_cast<const unsigned char *>( memchr( cursor, '\n', end - cursor ) );
	const unsigned char *rowEnd	 = newline != NULL ? newline : end;
	const int			 length	 = int( rowEnd - cursor );
	row.SetNum( length + 1 );
	memcpy( row.Ptr( ), cursor, length );
	row[ length ] = '\0';
	cursor		  = newline != NULL ? newline + 1 : end;
	return true;
}

const char *SkipRavenSpace( const char *cursor ) {
	while ( *cursor != '\0' && static_cast<unsigned char>( *cursor ) <= ' ' ) {
		++cursor;
	}
	return cursor;
}

bool AtRavenRowEnd( const char *cursor ) {
	cursor = SkipRavenSpace( cursor );
	return *cursor == '\0' || ( cursor[ 0 ] == '/' && cursor[ 1 ] == '/' );
}

bool ReadRavenSkinRow( const char *row, int length, ravenSkinEntry_t &entry ) {
	idLexer lexer( RAVEN_TEXT_FLAGS | LEXFL_ALLOWPATHNAMES );
	if ( !lexer.LoadMemory( row, length, "Raven skin" ) ) {
		return false;
	}
	idToken		token;
	const char *surface = SkipRavenSpace( row );
	if ( !lexer.ReadToken( &token ) || row + lexer.GetLastWhiteSpaceEnd( ) != surface ||
		 ( token.type == TT_PUNCTUATION && token == "," ) ) {
		return false;
	}
	do {
		if ( !lexer.ReadToken( &token ) ) {
			return false;
		}
	} while ( token.type != TT_PUNCTUATION || token != "," );
	const char *surfaceEnd = row + lexer.GetLastWhiteSpaceEnd( );
	while ( surfaceEnd > surface && static_cast<unsigned char>( surfaceEnd[ -1 ] ) <= ' ' ) {
		--surfaceEnd;
	}
	const char *shader = SkipRavenSpace( row + lexer.GetFileOffset( ) );
	if ( !lexer.ReadToken( &token ) || row + lexer.GetLastWhiteSpaceEnd( ) != shader ) {
		return false;
	}
	const char *shaderEnd = row + lexer.GetFileOffset( );
	// Tokens like [nomaterial] are several native lexer tokens, but the
	// Raven format treats the entire adjacent span as one shader name.
	while ( !AtRavenRowEnd( shaderEnd ) ) {
		if ( !lexer.ReadToken( &token ) || row + lexer.GetLastWhiteSpaceEnd( ) != shaderEnd ) {
			return false;
		}
		shaderEnd = row + lexer.GetFileOffset( );
	}
	const int surfaceLength = int( surfaceEnd - surface );
	const int shaderLength	= int( shaderEnd - shader );
	if ( surfaceLength <= 0 || surfaceLength >= int( sizeof( entry.surface ) ) || shaderLength <= 0 ||
		 shaderLength >= int( sizeof( entry.shader ) ) || memchr( shader, ',', shaderLength ) != NULL ||
		 memchr( shader, '"', shaderLength ) != NULL || memchr( shader, '\\', shaderLength ) != NULL ) {
		return false;
	}
	memcpy( entry.surface, surface, surfaceLength );
	memcpy( entry.shader, shader, shaderLength );
	return true;
}

bool ReadRavenClipNumbers( idLexer &lexer, const char *row, int ( &values )[ 4 ] ) {
	for ( int index = 0; index < 4; ++index ) {
		const char *number = SkipRavenSpace( row + lexer.GetFileOffset( ) );
		idToken		token;
		if ( !lexer.ReadToken( &token ) || token.type != TT_NAME || token.Length( ) >= 16 ||
			 row + lexer.GetLastWhiteSpaceEnd( ) != number ) {
			return false;
		}
		char	  *end;
		const long value = strtol( token.c_str( ), &end, 10 );
		if ( end == token.c_str( ) || *end != '\0' || value < -100000 || value > 100000 ) {
			return false;
		}
		values[ index ] = int( value );
		if ( index < 3 && static_cast<unsigned char>( row[ lexer.GetFileOffset( ) ] ) > ' ' ) {
			return false;
		}
	}
	return AtRavenRowEnd( row + lexer.GetFileOffset( ) );
}

} // namespace

// GenericParser2 reads an unquoted value up to a comment or line break.
// Keep internal whitespace and adjacent punctuation, including extensions
// split by the native lexer. A quoted value ends at its closing quote.
static bool RavenValue( idLexer &lexer, const idToken &first, idStr &value ) {
	constexpr int tokenSize = 1024;
	if ( first.IsEmpty( ) || first.Length( ) >= tokenSize || first == "{" || first == "}" || first == "[" ||
		 first == "]" ) {
		return false;
	}
	value = first;
	if ( first.type == TT_STRING ) {
		return true;
	}
	idToken next;
	while ( lexer.ReadTokenOnLine( &next ) ) {
		idStr gap;
		lexer.GetLastWhiteSpace( gap );
		if ( next == "]" || next == "}" || gap.Find( "/*" ) >= 0 ) {
			lexer.UnreadToken( &next );
			break;
		}
		if ( value.Length( ) + gap.Length( ) + next.Length( ) >= tokenSize ) {
			return false;
		}
		value += gap;
		value += next;
	}
	return !lexer.HadError( );
}

bool ReadRavenList( idLexer &lexer, idStr *values, int capacity, int &count, bool firstOnly ) {
	count = 0;
	if ( !values || capacity < 1 ) {
		return false;
	}
	int		used = 0;
	idToken token;
	while ( lexer.ReadToken( &token ) ) {
		if ( token == "]" ) {
			count = used;
			return !lexer.HadError( );
		}
		idStr value;
		if ( !RavenValue( lexer, token, value ) ) {
			return false;
		}
		if ( !firstOnly || !used ) {
			if ( used == capacity ) {
				return false;
			}
			values[ used++ ] = value;
		}
	}
	return false;
}

bool ReadRavenValues( idLexer &lexer, idStr *values, int capacity, int &count ) {
	count = 0;
	idToken token;
	if ( !values || capacity < 1 || !lexer.ReadToken( &token ) ) {
		return false;
	}
	if ( token == "[" ) {
		return ReadRavenList( lexer, values, capacity, count );
	}
	if ( !RavenValue( lexer, token, values[ 0 ] ) ) {
		return false;
	}
	count = 1;
	return true;
}

bool ReadRavenSkin( const unsigned char *data, int length, idList<ravenSkinEntry_t> &out ) {
	out.Clear( );
	if ( !ValidRavenText( data, length ) ) {
		return false;
	}
	idList<ravenSkinEntry_t> entries;
	idList<char>			 row;
	const unsigned char		*end = data + length;
	while ( NextRavenRow( data, end, row ) ) {
		if ( AtRavenRowEnd( row.Ptr( ) ) ) {
			continue;
		}
		ravenSkinEntry_t entry = { };
		if ( entries.Num( ) >= MAX_RAVEN_SKIN_ENTRIES || !ReadRavenSkinRow( row.Ptr( ), row.Num( ) - 1, entry ) ) {
			return false;
		}
		entries.Append( entry );
	}
	if ( entries.Num( ) == 0 ) {
		return false;
	}
	out.Swap( entries );
	return true;
}

bool ReadRavenClip( const unsigned char *data, int length, const char *name, int totalFrames, ravenClip_t &out ) {
	if ( !ValidRavenText( data, length ) || name == NULL || name[ 0 ] == '\0' || totalFrames <= 0 ) {
		return false;
	}
	bool				 found = false;
	ravenClip_t			 clip;
	idList<char>		 row;
	const unsigned char *end = data + length;
	while ( NextRavenRow( data, end, row ) ) {
		const char *start = SkipRavenSpace( row.Ptr( ) );
		if ( AtRavenRowEnd( start ) ) {
			continue;
		}
		idLexer lexer( RAVEN_TEXT_FLAGS | LEXFL_ONLYSTRINGS );
		idToken label;
		if ( !lexer.LoadMemory( row.Ptr( ), row.Num( ) - 1, "Raven animation.cfg" ) || !lexer.ReadToken( &label ) ||
			 label.type != TT_NAME || label.Length( ) >= 128 || row.Ptr( ) + lexer.GetLastWhiteSpaceEnd( ) != start ||
			 label.Icmp( name ) != 0 || static_cast<unsigned char>( row[ lexer.GetFileOffset( ) ] ) > ' ' ) {
			continue;
		}
		int values[ 4 ];
		if ( found || !ReadRavenClipNumbers( lexer, row.Ptr( ), values ) || values[ 0 ] < 0 || values[ 1 ] <= 0 ||
			 values[ 1 ] > totalFrames - values[ 0 ] || values[ 2 ] < -1 || values[ 2 ] > values[ 1 ] ||
			 values[ 3 ] == 0 || values[ 3 ] < -1000 || values[ 3 ] > 1000 ) {
			return false;
		}
		clip  = { values[ 0 ], values[ 1 ], values[ 2 ], values[ 3 ] };
		found = true;
	}
	if ( found ) {
		out = clip;
	}
	return found;
}

bool ReadRavenAnimationTable( const unsigned char *data, int length, int totalFrames, idList<ravenNamedClip_t> &out,
							  idStr &invalidClip ) {
	out.Clear( );
	invalidClip.Clear( );
	if ( !ValidRavenText( data, length ) || totalFrames <= 0 ) {
		return false;
	}
	idList<ravenNamedClip_t> clips;
	idList<char>			 row;
	const unsigned char		*end = data + length;
	while ( NextRavenRow( data, end, row ) ) {
		if ( AtRavenRowEnd( row.Ptr( ) ) ) {
			continue;
		}
		idLexer lexer( RAVEN_TEXT_FLAGS | LEXFL_ONLYSTRINGS );
		idToken label;
		if ( !lexer.LoadMemory( row.Ptr( ), row.Num( ) - 1, "Raven animation.cfg" ) || !lexer.ReadToken( &label ) ) {
			return false;
		}
		invalidClip = label;
		int values[ 4 ];
		if ( label.type != TT_NAME || label.Length( ) >= 128 || clips.Num( ) >= 8192 ||
			 !ReadRavenClipNumbers( lexer, row.Ptr( ), values ) || values[ 0 ] < 0 || values[ 1 ] < 0 ||
			 ( values[ 1 ] > 0 &&
			   ( values[ 0 ] >= totalFrames || values[ 1 ] > totalFrames - values[ 0 ] || values[ 2 ] < -1 ||
				 values[ 2 ] > values[ 1 ] || values[ 3 ] == 0 || values[ 3 ] < -1000 || values[ 3 ] > 1000 ) ) ) {
			return false;
		}
		bool repeated = false;
		for ( int index = 0; index < clips.Num( ); ++index ) {
			if ( clips[ index ].name.Icmp( label ) == 0 ) {
				const ravenClip_t &prior = clips[ index ].clip;
				if ( prior.first != values[ 0 ] || prior.count != values[ 1 ] || prior.loopFrames != values[ 2 ] ||
					 prior.frameRate != values[ 3 ] ) {
					return false;
				}
				repeated = true;
				break;
			}
		}
		if ( repeated ) {
			continue;
		}
		ravenNamedClip_t &entry = clips.Alloc( );
		entry.name				= label;
		entry.clip				= { values[ 0 ], values[ 1 ], values[ 2 ], values[ 3 ] };
	}
	invalidClip.Clear( );
	out.Swap( clips );
	return out.Num( ) > 0;
}

} // namespace q3converter
