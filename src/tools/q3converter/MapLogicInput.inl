// Copyright (C) 2026 JKX
// Keep duplicate keys and source order for comparing spawners and script owners.
struct logicPair_t {
	const char *key;
	const char *value;
};

struct logicEntity_t {
	int					id = -1;
	idList<logicPair_t> pairs;

	const char *Get( const char *key ) const {
		for ( int i = 0; i < pairs.Num( ); ++i ) {
			if ( LogicEqual( key, pairs[ i ].key ) ) {
				return pairs[ i ].value;
			}
		}
		return "";
	}
};

// Converted maps use quoted epairs without escape processing. Geometry is
// irrelevant here, but a brace in a comment or material must not end a brush.
class logicMapReader_t {
	char *cursor;

	bool Space( ) {
		for ( ;; ) {
			while ( isspace( ( unsigned char )*cursor ) ) {
				++cursor;
			}
			if ( cursor[ 0 ] == '/' && cursor[ 1 ] == '/' ) {
				cursor += strcspn( cursor, "\r\n" );
			} else if ( cursor[ 0 ] == '/' && cursor[ 1 ] == '*' ) {
				cursor = strstr( cursor + 2, "*/" );
				if ( !cursor ) {
					return false;
				}
				cursor += 2;
			} else {
				return true;
			}
		}
	}

	bool String( const char *&value ) {
		if ( *cursor != '"' ) {
			return false;
		}
		value  = ++cursor;
		cursor = strchr( cursor, '"' );
		if ( !cursor ) {
			return false;
		}
		*cursor++ = 0;
		return true;
	}

	bool Primitive( ) {
		int depth = 1;
		++cursor;
		while ( depth ) {
			cursor = strpbrk( cursor, "{}/\"" );
			if ( !cursor ) {
				return false;
			}
			if ( *cursor == '"' ) {
				cursor = strchr( cursor + 1, '"' );
				if ( !cursor ) {
					return false;
				}
			} else if ( *cursor == '/' ) {
				if ( cursor[ 1 ] == '/' || cursor[ 1 ] == '*' ) {
					if ( !Space( ) ) {
						return false;
					}
					continue;
				}
			} else {
				depth += *cursor == '{' ? 1 : -1;
			}
			++cursor;
		}
		return true;
	}

	bool Entity( logicEntity_t &entity ) {
		while ( Space( ) ) {
			if ( *cursor == '}' ) {
				++cursor;
				const char *source = entity.Get( "q3_source_entity" );
				if ( *source ) {
					char *end;
					errno		  = 0;
					const long id = strtol( source, &end, 10 );
					if ( errno || end == source || *end || id < -1 || id > INT_MAX ) {
						return false;
					}
					entity.id = int( id );
				}
				return true;
			}
			if ( *cursor == '{' ) {
				if ( !Primitive( ) ) {
					return false;
				}
				continue;
			}
			logicPair_t pair;
			if ( !String( pair.key ) || !*pair.key || !Space( ) || !String( pair.value ) ) {
				return false;
			}
			entity.pairs.Append( pair );
		}
		return false;
	}

public:
	bool Read( char *map, idList<logicEntity_t> &outputs ) {
		cursor = map;
		if ( !cursor || !Space( ) ) {
			return false;
		}
		if ( !strncmp( cursor, "Version", 7 ) && isspace( ( unsigned char )cursor[ 7 ] ) ) {
			cursor += 7;
			if ( !Space( ) || ( *cursor != '2' && *cursor != '3' ) ) {
				return false;
			}
			++cursor;
		}
		while ( Space( ) ) {
			if ( !*cursor ) {
				return outputs.Num( ) != 0;
			}
			if ( *cursor++ != '{' || !Entity( outputs.Alloc( ) ) ) {
				return false;
			}
		}
		return false;
	}
};

static bool ReadLogicEntities( const bspView_t &bsp, char *map, idList<logicEntity_t> &sources,
							   idList<logicEntity_t> &outputs, idList<char> &storage ) {
	sources.Clear( );
	outputs.Clear( );
	entityView_t view;
	if ( !view.Open( bsp ) || !view.Count( ) ) {
		return false;
	}
	// The native index stores byte ranges, including unquoted BSP tokens.
	// Terminate in a separate copy so other validator passes retain the BSP.
	const int bytes = bsp.LumpBytes( LUMP_ENTITIES );
	storage.SetNum( bytes + 1 );
	memcpy( storage.Ptr( ), bsp.LumpData( LUMP_ENTITIES ), bytes );
	storage[ bytes ] = 0;
	sources.SetNum( view.Count( ) );
	for ( int i = 0; i < view.Count( ); ++i ) {
		logicEntity_t &entity = sources[ i ];
		entity.id			  = i;
		entity.pairs.SetNum( view.Entity( i )->pairCount );
		for ( int j = 0; j < entity.pairs.Num( ); ++j ) {
			const entityPair_t &pair						 = *view.Pair( i, j );
			storage[ pair.key.offset + pair.key.length ]	 = 0;
			storage[ pair.value.offset + pair.value.length ] = 0;
			entity.pairs[ j ] = { storage.Ptr( ) + pair.key.offset, storage.Ptr( ) + pair.value.offset };
		}
	}
	outputs.SetGranularity( 512 );
	logicMapReader_t reader;
	return reader.Read( map, outputs );
}
