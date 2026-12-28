// Copyright (C) 2026 JKX
#include "Q3Entities.h"
#include "../../framework/GameDirPolicy.h"

namespace q3converter {
bool entityView_t::Fail( entityError_t error ) {
	diagnostic.error  = error;
	diagnostic.offset = position;
	diagnostic.entity = entityCount;
	return false;
}

bool entityView_t::Step( ) {
	if ( diagnostic.references == settings.limits.maximumReferences ) {
		return Fail( ENTITIES_WORK_LIMIT );
	}
	if ( ( diagnostic.references & 1023 ) == 0 && settings.limits.cancelled != NULL &&
		 settings.limits.cancelled( settings.limits.context ) ) {
		return Fail( ENTITIES_CANCELLED );
	}
	++diagnostic.references;
	++position;
	return true;
}

bool entityView_t::Space( ) {
	while ( position < length ) {
		const unsigned char c = data[ position ];
		if ( c == 0 ) {
			while ( position < length ) {
				if ( data[ position ] > 32 ) {
					return Fail( ENTITIES_BAD_PADDING );
				}
				if ( !Step( ) ) {
					return false;
				}
			}
			break;
		}
		if ( c <= 32 ) {
			if ( !Step( ) ) {
				return false;
			}
		} else if ( c == '/' && position + 1 < length && data[ position + 1 ] == '/' ) {
			while ( position < length && data[ position ] != '\n' && data[ position ] != 0 ) {
				if ( !Step( ) ) {
					return false;
				}
			}
		} else if ( c == '/' && position + 1 < length && data[ position + 1 ] == '*' ) {
			if ( !Step( ) || !Step( ) ) {
				return false;
			}
			while ( position + 1 < length && data[ position ] != 0 &&
					!( data[ position ] == '*' && data[ position + 1 ] == '/' ) ) {
				if ( !Step( ) ) {
					return false;
				}
			}
			if ( position + 1 >= length || data[ position ] == 0 ) {
				return Fail( ENTITIES_BAD_SYNTAX );
			}
			if ( !Step( ) || !Step( ) ) {
				return false;
			}
		} else {
			break;
		}
	}
	return true;
}

bool entityView_t::Token( entityString_t &out ) {
	if ( !Space( ) ) {
		return false;
	}
	if ( position >= length || data[ position ] == '{' || data[ position ] == '}' ) {
		return Fail( ENTITIES_BAD_SYNTAX );
	}
	const bool quoted = data[ position ] == '"';
	if ( quoted && !Step( ) ) {
		return false;
	}
	out.offset = position;
	while ( position < length ) {
		const unsigned char c = data[ position ];
		if ( c == 0 ) {
			if ( quoted ) {
				return Fail( ENTITIES_BAD_SYNTAX );
			}
			break;
		}
		if ( quoted ? c == '"' : c <= 32 || c == '{' || c == '}' ) {
			break;
		}
		if ( position - out.offset == settings.maximumTokenBytes ) {
			return Fail( ENTITIES_TOKEN_LIMIT );
		}
		if ( !Step( ) ) {
			return false;
		}
	}
	out.length = position - out.offset;
	if ( quoted ) {
		if ( position >= length || data[ position ] != '"' ) {
			return Fail( ENTITIES_BAD_SYNTAX );
		}
		return Step( );
	}
	return true;
}

bool entityView_t::Parse( bool store ) {
	position	= 0;
	entityCount = 0;
	pairCount	= 0;
	while ( Space( ) && position < length ) {
		if ( entityCount == settings.maximumEntities ) {
			return Fail( ENTITIES_RECORD_LIMIT );
		}
		if ( data[ position ] != '{' ) {
			return Fail( ENTITIES_BAD_SYNTAX );
		}
		entityRecord_t entity = { position, 0, pairCount, 0 };
		if ( !Step( ) ) {
			return false;
		}
		while ( Space( ) && position < length && data[ position ] != '}' ) {
			if ( pairCount == settings.maximumPairs || entity.pairCount == settings.maximumPairsPerEntity ) {
				return Fail( ENTITIES_RECORD_LIMIT );
			}
			entityPair_t pair;
			if ( !Token( pair.key ) || pair.key.length == 0 || !Token( pair.value ) ) {
				return diagnostic.error == ENTITIES_OK ? Fail( ENTITIES_BAD_SYNTAX ) : false;
			}
			if ( store ) {
				pairs[ pairCount ] = pair;
			}
			++pairCount;
			++entity.pairCount;
		}
		if ( diagnostic.error != ENTITIES_OK ) {
			return false;
		}
		if ( position >= length || data[ position ] != '}' ) {
			return Fail( ENTITIES_BAD_SYNTAX );
		}
		if ( !Step( ) ) {
			return false;
		}
		entity.length = position - entity.offset;
		if ( store ) {
			entities[ entityCount ] = entity;
		}
		++entityCount;
	}
	return diagnostic.error == ENTITIES_OK;
}

bool entityView_t::Open( const bspView_t &bsp, const entitySettings_t &options ) {
	position	= 0;
	entityCount = 0;
	pairCount	= 0;
	valid		= false;
	entities.Clear( );
	pairs.Clear( );
	diagnostic = entityDiagnostic_t( );
	settings   = options;
	data	   = bsp.LumpData( LUMP_ENTITIES );
	length	   = bsp.LumpBytes( LUMP_ENTITIES );
	if ( !bsp.IsValid( ) || settings.maximumTokenBytes < 0 || settings.maximumEntities < 0 ||
		 settings.maximumPairs < 0 || settings.maximumPairsPerEntity < 0 || length > settings.maximumInputBytes ) {
		return Fail( ENTITIES_BAD_SOURCE );
	}
	if ( uint64_t( bsp.FileBytes( ) ) + sizeof( entityView_t ) + 4096 > settings.limits.memoryLimit ) {
		return Fail( ENTITIES_MEMORY_LIMIT );
	}
	if ( settings.limits.cancelled != NULL && settings.limits.cancelled( settings.limits.context ) ) {
		return Fail( ENTITIES_CANCELLED );
	}
	if ( !Parse( false ) ) {
		return false;
	}
	diagnostic.requiredBytes = uint64_t( bsp.FileBytes( ) ) + sizeof( entityView_t ) + 4096 +
							   uint64_t( entityCount ) * sizeof( entityRecord_t ) +
							   uint64_t( pairCount ) * sizeof( entityPair_t );
	if ( diagnostic.requiredBytes > settings.limits.memoryLimit ) {
		return Fail( ENTITIES_MEMORY_LIMIT );
	}
	entities.SetNum( entityCount );
	pairs.SetNum( pairCount );
	if ( !Parse( true ) ) {
		entities.Clear( );
		pairs.Clear( );
		return false;
	}
	valid = true;
	return true;
}

bool entityView_t::IsValid( ) const {
	return valid;
}

int entityView_t::Count( ) const {
	return valid ? entities.Num( ) : 0;
}

int entityView_t::PairCount( ) const {
	return valid ? pairs.Num( ) : 0;
}

uint64_t entityView_t::MemoryBytes( ) const {
	return sizeof( entityView_t ) + 4096 + uint64_t( entities.NumAllocated( ) ) * sizeof( entityRecord_t ) +
		   uint64_t( pairs.NumAllocated( ) ) * sizeof( entityPair_t );
}

const entityDiagnostic_t &entityView_t::Diagnostic( ) const {
	return diagnostic;
}

const entityRecord_t *entityView_t::Entity( int index ) const {
	return valid && index >= 0 && index < entities.Num( ) ? &entities[ index ] : NULL;
}

const entityPair_t *entityView_t::Pair( int entity, int index ) const {
	const entityRecord_t *record = Entity( entity );
	return record != NULL && index >= 0 && index < record->pairCount ? &pairs[ record->firstPair + index ] : NULL;
}

const char *entityView_t::StringData( const entityString_t &value ) const {
	return valid && value.offset >= 0 && value.length >= 0 && value.offset <= length &&
				   value.length <= length - value.offset
			   ? reinterpret_cast<const char *>( data + value.offset )
			   : NULL;
}

bool entityView_t::CopyString( const entityString_t &value, char *out, int capacity ) const {
	const char *source = StringData( value );
	if ( source == NULL || out == NULL || capacity <= value.length ) {
		return false;
	}
	memcpy( out, source, value.length );
	out[ value.length ] = '\0';
	return true;
}

// BSP strings carry literal separators. Normalize only asset keys before
// archive lookup and leave script names and raw entity strings intact.
bool entityView_t::CopyAssetPath( int entity, const char *key, char *out, int capacity ) const {
	return CopyAssetValue( Find( entity, key ), out, capacity );
}

bool entityView_t::CopyAssetValue( const entityString_t *value, char *out, int capacity ) const {
	if ( !out || capacity <= 0 ) {
		return false;
	}
	out[ 0 ]					= '\0';
	if ( !value ) {
		return true;
	}
	if ( !CopyString( *value, out, capacity ) ) {
		return false;
	}
	for ( char *at = out; *at; ++at ) {
		if ( *at < 32 || *at > 126 || *at == '"' ) {
			return false;
		}
		if ( *at == '\\' ) {
			*at = '/';
		}
	}
	return true;
}

bool entityView_t::Equal( const entityString_t &value, const char *text ) const {
	const char *source = StringData( value );
	if ( source == NULL || text == NULL ) {
		return false;
	}
	for ( int i = 0; i < value.length; ++i ) {
		if ( text[ i ] == '\0' || idGameDirPolicy::LowerASCII( static_cast<unsigned char>( text[ i ] ) ) !=
									  idGameDirPolicy::LowerASCII( static_cast<unsigned char>( source[ i ] ) ) ) {
			return false;
		}
	}
	return text[ value.length ] == '\0';
}

const entityString_t *entityView_t::Find( int entity, const char *key ) const {
	const entityRecord_t *record = Entity( entity );
	if ( record != NULL ) {
		for ( int i = 0; i < record->pairCount; ++i ) {
			const entityPair_t *pair = Pair( entity, i );
			if ( Equal( pair->key, key ) ) {
				return &pair->value;
			}
		}
	}
	return NULL;
}

const entityString_t *entityView_t::LastField( int entity, const char *key, const char *alias ) const {
	const entityRecord_t *record = Entity( entity );
	if ( record ) {
		for ( int i = record->pairCount - 1; i >= 0; --i ) {
			const entityPair_t *pair = Pair( entity, i );
			if ( Equal( pair->key, key ) || ( alias && Equal( pair->key, alias ) ) ) {
				return &pair->value;
			}
		}
	}
	return NULL;
}

bool entityView_t::Numbers( int entity, const char *key, float *out, int count, bool &found ) const {
	const entityString_t *value = Find( entity, key );
	found						= value != NULL;
	if ( !found ) {
		return Entity( entity ) != NULL;
	}
	return FieldNumbers( *value, out, count );
}

bool entityView_t::FieldNumbers( const entityString_t &field, float *out, int count ) const {
	char text[ 256 ];
	if ( !out || count < 1 || count > 3 || !CopyString( field, text, sizeof( text ) ) ) {
		return false;
	}
	char *cursor = text;
	float result[ 3 ];
	for ( int component = 0; component < count; ++component ) {
		while ( *cursor != '\0' && static_cast<unsigned char>( *cursor ) <= 32 ) {
			++cursor;
		}
		char *start = cursor;
		if ( *cursor == '-' || *cursor == '+' ) {
			++cursor;
		}
		int digits = 0;
		while ( *cursor >= '0' && *cursor <= '9' ) {
			++digits;
			++cursor;
		}
		if ( *cursor == '.' ) {
			++cursor;
			while ( *cursor >= '0' && *cursor <= '9' ) {
				++digits;
				++cursor;
			}
		}
		if ( digits == 0 ) {
			return false;
		}
		if ( *cursor == 'e' || *cursor == 'E' ) {
			++cursor;
			if ( *cursor == '-' || *cursor == '+' ) {
				++cursor;
			}
			char *exponent = cursor;
			while ( *cursor >= '0' && *cursor <= '9' ) {
				++cursor;
			}
			if ( cursor == exponent ) {
				return false;
			}
		}
		if ( *cursor != '\0' && static_cast<unsigned char>( *cursor ) > 32 ) {
			return false;
		}
		result[ component ] = float( atof( start ) );
		if ( !bspView_t::FloatIsFinite( result[ component ] ) ) {
			return false;
		}
	}
	while ( *cursor != '\0' && static_cast<unsigned char>( *cursor ) <= 32 ) {
		++cursor;
	}
	if ( *cursor != '\0' ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		out[ i ] = result[ i ];
	}
	return true;
}

bool entityView_t::Vector( int entity, const char *key, float out[ 3 ], bool &found ) const {
	found = false;
	return out != NULL && Numbers( entity, key, out, 3, found );
}

bool entityView_t::Scalar( int entity, const char *key, float &out, bool &found ) const {
	return Numbers( entity, key, &out, 1, found );
}

bool IsKejimPostExit( const entityView_t &entities ) {
	static const struct {
		int			entity;
		const char *key;
		const char *value;
	} expected[] = { { 278, "classname", "target_level_change" },
					 { 278, "targetname", "to_kejim_base" },
					 { 278, "mapname", "kejim_base" },
					 { 279, "classname", "trigger_once" },
					 { 279, "target", "to_kejim_base" },
					 { 279, "model", "*118" },
					 { 279, "spawnflags", "1" } };

	if ( !entities.IsValid( ) || entities.Count( ) < 280 || entities.Entity( 278 )->pairCount != 4 ||
		 entities.Entity( 279 )->pairCount != 4 ) {
		return false;
	}
	for ( unsigned int i = 0; i < sizeof( expected ) / sizeof( expected[ 0 ] ); ++i ) {
		const entityString_t *value = entities.Find( expected[ i ].entity, expected[ i ].key );
		if ( value == NULL || !entities.Equal( *value, expected[ i ].value ) ) {
			return false;
		}
	}
	float origin[ 3 ];
	bool  hasOrigin;
	return entities.Vector( 278, "origin", origin, hasOrigin ) && hasOrigin;
}
} // namespace q3converter
