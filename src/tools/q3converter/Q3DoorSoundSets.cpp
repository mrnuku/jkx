// Copyright (C) 2026 JKX
#include "Q3DoorSoundSets.h"
#include "../../idlib/Lexer.h"

namespace q3converter {

static constexpr int MAX_DOOR_SOUND_SETS = 4096;

int doorSoundLibrary_t::FindIndex( const char *name ) const {
	const int key = index.GenerateKey( name, false );
	for ( int i = index.First( key ); i >= 0; i = index.Next( i ) ) {
		if ( sets[ i ].name.Icmp( name ) == 0 ) {
			return i;
		}
	}
	return -1;
}

const doorSoundSet_t *doorSoundLibrary_t::Find( const char *name ) const {
	if ( name == NULL || *name == '\0' ) {
		return NULL;
	}
	const int found = FindIndex( name );
	return found >= 0 && sets[ found ].complete ? &sets[ found ] : NULL;
}

static bool ReadDoorWaves( idLexer &lexer, doorSoundSet_t &set ) {
	idToken directory;
	if ( !lexer.ReadToken( &directory ) ) {
		return false;
	}
	for ( int i = 0; i < DOOR_SOUND_CUE_COUNT; ++i ) {
		idToken sample;
		if ( !lexer.ReadToken( &sample ) ) {
			return false;
		}
		if ( sample.Icmp( "null" ) == 0 ) {
			continue;
		}
		char	  path[ 512 ];
		const int length = idStr::snPrintf( path, sizeof( path ), "sound/%s/%s", directory.c_str( ), sample.c_str( ) );
		if ( length < 0 || length >= int( sizeof( path ) ) ) {
			return false;
		}
		set.samples[ i ] = path;
	}
	return true;
}

bool doorSoundLibrary_t::Open( const char *data, int size, bool lastDefinitionWins ) {
	sets.Clear( );
	index.Clear( );
	if ( size < 0 || size > MAX_DOOR_SOUND_FILE_BYTES || ( data == NULL && size != 0 ) ) {
		return false;
	}
	int pending = -1;
	for ( int offset = 0; offset < size; ) {
		const char *start	= data + offset;
		const char *newline = static_cast<const char *>( memchr( start, '\n', size - offset ) );
		const int	length	= newline != NULL ? int( newline - start ) : size - offset;
		offset += length + int( newline != NULL );
		char line[ 1024 ];
		if ( length == 0 || length >= int( sizeof( line ) ) ) {
			continue;
		}

		// Keep Raven's semicolon comment delimiter and the line-local token
		// scope used by the original adapter. idLexer owns token boundaries.
		int			tokenBytes = length;
		const char *comment	   = static_cast<const char *>( memchr( start, ';', tokenBytes ) );
		if ( comment != NULL ) {
			tokenBytes = int( comment - start );
		}
		const char *terminator = static_cast<const char *>( memchr( start, '\0', tokenBytes ) );
		if ( terminator != NULL ) {
			tokenBytes = int( terminator - start );
		}
		memcpy( line, start, tokenBytes );
		line[ tokenBytes ] = '\0';
		idLexer lexer( line, tokenBytes, "Raven door soundset",
					   LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_ALLOWPATHNAMES |
						   LEXFL_NOSTRINGESCAPECHARS | LEXFL_ALLOWIPADDRESSES | LEXFL_ONLYSTRINGS );
		idToken keyword;
		if ( !lexer.ReadToken( &keyword ) ) {
			continue;
		}
		if ( keyword.Icmp( "bmodelSet" ) == 0 ) {
			pending = -1;
			idToken name;
			idToken extra;
			if ( !lexer.ReadToken( &name ) || name.Length( ) == 0 || name.Length( ) >= 128 ||
				 lexer.ReadToken( &extra ) ) {
				continue;
			}
			const int prior = FindIndex( name.c_str( ) );
			if ( prior >= 0 ) {
				// Both SP versions of CSetGroup::AddSet replace the name
				// lookup. In particular reactor_beam appears twice.
				if ( lastDefinitionWins ) {
					sets[ prior ]	   = doorSoundSet_t( );
					sets[ prior ].name = name;
					pending			   = prior;
				}
				continue;
			}
			if ( sets.Num( ) == MAX_DOOR_SOUND_SETS ) {
				sets.Clear( );
				index.Clear( );
				return false;
			}
			doorSoundSet_t set;
			set.name = name;
			pending	 = sets.Append( set );
			index.Add( index.GenerateKey( name.c_str( ), false ), pending );
		} else if ( pending >= 0 && keyword.Icmp( "subWaves" ) == 0 ) {
			sets[ pending ].complete = ReadDoorWaves( lexer, sets[ pending ] );
			pending					 = -1;
		}
	}
	return true;
}

} // namespace q3converter
