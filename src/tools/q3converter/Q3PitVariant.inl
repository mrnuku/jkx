// JK2 Pit2 was authored as a small change to Pit. Apply the same explicit
// entity delta as the standalone packaging tool without rewriting brushes.
static const char pitVariant[] =
#include "Q3PitVariant.inc"
	;

struct pitEntity_t {
	idDict		fields;
	idList<int> keys;
	idList<int> values;
	int			start	 = 0;
	int			end		 = 0;
	bool		geometry = false;

	bool Read( idLexer &lexer, const idToken &opening ) {
		if ( opening.type != TT_PUNCTUATION || opening != "{" ) {
			return false;
		}
		start = lexer.GetLastWhiteSpaceEnd( );
		idToken key;
		while ( lexer.ReadToken( &key ) ) {
			if ( key.type == TT_PUNCTUATION && key == "}" ) {
				end = lexer.GetFileOffset( );
				return fields.GetNumKeyVals( ) > 0;
			}
			if ( key.type == TT_PUNCTUATION && key == "{" ) {
				geometry = true;
				if ( !lexer.SkipBracedSection( false ) ) {
					return false;
				}
				continue;
			}
			keys.Append( lexer.GetLastWhiteSpaceEnd( ) );
			idToken value;
			if ( key.type != TT_STRING || key.IsEmpty( ) || fields.FindKey( key ) || !lexer.ReadToken( &value ) ||
				 value.type != TT_STRING ) {
				return false;
			}
			fields.Set( key, value );
			values.Append( lexer.GetLastWhiteSpaceEnd( ) );
		}
		return false;
	}
};

static bool BuildPitVariant( const char *pit, int length, idStr &pit2 ) {
	if ( !pit || length <= 0 || length > 64 * 1024 * 1024 || memchr( pit, 0, length ) ) {
		return false;
	}
	const int flags = LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS;
	idLexer	  recipe( flags );
	idLexer	  map( flags );
	idStr	  source;
	source.Append( pit, length );
	if ( !recipe.LoadMemory( pitVariant, sizeof( pitVariant ) - 1, "jk2/pit2" ) ||
		 !map.LoadMemory( source, length, "jk2/pit" ) || !map.ExpectTokenString( "Version" ) ||
		 !map.ExpectTokenString( "3" ) ) {
		return false;
	}
	idToken				token;
	idList<pitEntity_t> edits;
	idDict				lookup;
	while ( recipe.ReadToken( &token ) ) {
		pitEntity_t &edit = edits.Alloc( );
		if ( !edit.Read( recipe, token ) || edit.geometry ) {
			return false;
		}
		const char *name = edit.fields.GetString( "name" );
		if ( !*name || lookup.FindKey( name ) ) {
			return false;
		}
		lookup.SetInt( name, edits.Num( ) - 1 );
	}
	idDict seen;
	idStr  result;
	int	   offset = 0;
	int	   lights = 0;
	while ( map.ReadToken( &token ) ) {
		pitEntity_t entity;
		if ( !entity.Read( map, token ) ) {
			return false;
		}
		const idDict &fields = entity.fields;
		const idStr	  type	 = fields.GetString( "classname" );
		const idStr	  name	 = fields.GetString( "name", type );
		if ( type.IsEmpty( ) || name.IsEmpty( ) || seen.FindKey( name ) ) {
			return false;
		}
		seen.Set( name, type );
		if ( type == "light" ) {
			++lights;
		}
		const int index = lookup.GetInt( name, "-1" );
		if ( index < 0 ) {
			continue;
		}
		const idDict &edit = edits[ index ].fields;
		if ( name != edit.GetString( "name" ) || edit.FindKey( "classname" ) ) {
			return false;
		}
		if ( name == "worldspawn" ) {
			if ( type != "worldspawn" || idStr::Cmp( fields.GetString( "player" ), "player_pit" ) ||
				 idStr::Cmp( fields.GetString( "title", "jk2" ), "jk2" ) ) {
				return false;
			}
		} else if ( name == "q3_start_6" ) {
			if ( type != "info_player_start" || fields.FindKey( "target" ) || fields.FindKey( "target2" ) ||
				 entity.geometry ) {
				return false;
			}
		} else if ( type != "light" || name != idStr( "q3_light_" ) + fields.GetString( "q3_source_entity" ) ||
					entity.geometry ) {
			return false;
		}
		if ( edit.GetNumKeyVals( ) == 1 ) {
			result.Append( pit + offset, entity.start - offset );
			offset = entity.end;
			if ( offset < length && pit[ offset ] == '\r' ) {
				++offset;
			}
			if ( offset < length && pit[ offset ] == '\n' ) {
				++offset;
			}
			continue;
		}
		// Copy untouched key/value pairs, comments and primitive bodies verbatim.
		for ( int i = 0; i < fields.GetNumKeyVals( ); ++i ) {
			const idKeyValue *field	 = fields.GetKeyVal( i );
			const idKeyValue *change = edit.FindKey( field->GetKey( ) );
			if ( !change || !field->GetKey( ).Icmp( "name" ) ) {
				continue;
			}
			const int pos = entity.values[ i ] + 1;
			result.Append( pit + offset, pos - offset );
			result += change->GetValue( );
			offset = pos + field->GetValue( ).Length( );
		}
		for ( int i = 0; i < edit.GetNumKeyVals( ); ++i ) {
			const idKeyValue *field = edit.GetKeyVal( i );
			if ( !field->GetKey( ).Icmp( "name" ) || fields.FindKey( field->GetKey( ) ) ) {
				continue;
			}
			result.Append( pit + offset, entity.end - 1 - offset );
			offset = entity.end - 1;
			// Pooled dictionary keys are case-insensitive. Emit the authored spelling.
			const int first = edits[ index ].keys[ i ];
			const int last	= edits[ index ].values[ i ] + field->GetValue( ).Length( ) + 2;
			result.Append( pitVariant + first, last - first );
			result += "\n";
		}
	}
	if ( map.HadError( ) || recipe.HadError( ) || lights != 6 || idStr::Cmp( seen.GetString( "tavion" ), "tavion" ) ) {
		return false;
	}
	result.Append( pit + offset, length - offset );
	if ( pit[ length - 1 ] != '\n' ) {
		result += "\n";
	}
	for ( int i = 0; i < edits.Num( ); ++i ) {
		const pitEntity_t &edit = edits[ i ];
		if ( edit.fields.FindKey( "classname" ) ) {
			result.Append( pitVariant + edit.start, edit.end - edit.start );
			result += "\n";
		} else if ( !seen.FindKey( edit.fields.GetString( "name" ) ) ) {
			return false;
		}
	}
	pit2 = result;
	return true;
}

static bool TestPitVariant( ) {
	idStr	  pit	   = "Version 3\n{\n\"classname\" \"worldspawn\"\n\"player\" \"player_pit\"\n"
						 "// retained\n{\nbrushDef3\n{\n}\n}\n}\n"
						 "{\n\"classname\" \"tavion\"\n\"name\" \"tavion\"\n}\n"
						 "{\n\"classname\" \"info_player_start\"\n\"name\" \"q3_start_6\"\n}\n";
	const int lights[] = { 4, 7, 8, 9, 10, 11 };
	for ( int light : lights ) {
		pit += va( "{\n\"classname\" \"light\"\n\"name\" \"q3_light_%d\"\n\"q3_source_entity\" \"%d\"\n}\n", light,
				   light );
	}
	idStr result;
	if ( !BuildPitVariant( pit, pit.Length( ), result ) || result.Find( "\"player\" \"player_pit2\"" ) < 0 ||
		 result.Find( "// retained\n{\nbrushDef3\n{\n}\n}\n}\n" ) < 0 || result.Find( "q3_light_9" ) >= 0 ||
		 result.Find( "\"target2\" \"pit2_boss_meter\"" ) < 0 || result.Find( "\"item2\" \"shield_large\"" ) < 0 ) {
		return false;
	}
	idStr changed = pit;
	changed.Replace( "q3_light_7", "q3_light_8" );
	if ( BuildPitVariant( changed, changed.Length( ), result ) ) {
		return false;
	}
	changed = pit;
	changed.Replace( "\"name\" \"tavion\"", "\"name\" \"tavion\"\n\"name\" \"duplicate\"" );
	if ( BuildPitVariant( changed, changed.Length( ), result ) ) {
		return false;
	}
	changed = pit;
	changed.Replace( "\"name\" \"q3_start_6\"", "\"name\" \"q3_start_6\"\n\"target\" \"custom\"" );
	return !BuildPitVariant( changed, changed.Length( ), result );
}
