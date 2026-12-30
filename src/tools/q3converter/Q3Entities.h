// Copyright (C) 2026 JKX
// Bounded immutable index of Raven entity-lump records. Strings borrow BSP bytes.
#ifndef __Q3_CONVERTER_ENTITIES_H__
#define __Q3_CONVERTER_ENTITIES_H__
#include "Q3Bsp.h"

namespace q3converter {
enum entityError_t {
	ENTITIES_OK,
	ENTITIES_BAD_SOURCE,
	ENTITIES_BAD_SYNTAX,
	ENTITIES_BAD_PADDING,
	ENTITIES_TOKEN_LIMIT,
	ENTITIES_RECORD_LIMIT,
	ENTITIES_MEMORY_LIMIT,
	ENTITIES_WORK_LIMIT,
	ENTITIES_CANCELLED
};

struct entitySettings_t {
	bspSettings_t limits;
	int			  maximumInputBytes		= 16 * 1024 * 1024;
	int			  maximumTokenBytes		= 65536;
	int			  maximumEntities		= 65536;
	int			  maximumPairs			= 1024 * 1024;
	int			  maximumPairsPerEntity = 1024;
};

struct entityDiagnostic_t {
	entityError_t error			= ENTITIES_OK;
	int			  offset		= 0;
	int			  entity		= -1;
	uint64_t	  references	= 0;
	uint64_t	  requiredBytes = 0;
};

struct entityString_t {
	int offset;
	int length;
};

struct entityPair_t {
	entityString_t key;
	entityString_t value;
};

struct entityRecord_t {
	int offset;
	int length;
	int firstPair;
	int pairCount;
};

class entityView_t {
public:
	bool Open( const bspView_t &bsp, const entitySettings_t &options = entitySettings_t( ) );
	bool IsValid( ) const;
	int Count( ) const;
	int PairCount( ) const;
	uint64_t MemoryBytes( ) const;
	const entityDiagnostic_t &Diagnostic( ) const;
	const entityRecord_t *Entity( int index ) const;
	const entityPair_t *Pair( int entity, int index ) const;
	const char *StringData( const entityString_t &value ) const;
	bool CopyString( const entityString_t &value, char *out, int capacity ) const;

	// Campaign SP_fx_runner consumes the parsed field. Both arena games
	// use G_SpawnString directly and therefore see the first assignment.
	const entityString_t *EffectRunnerFile( int entity, bool multiplayer ) const {
		return multiplayer ? Find( entity, "fxFile" ) : LastField( entity, "fxFile" );
	}

	bool CopyAssetValue( const entityString_t *value, char *out, int capacity ) const;
	bool CopyAssetPath( int entity, const char *key, char *out, int capacity ) const;
	bool Equal( const entityString_t &value, const char *text ) const;
	// First matching key, like Raven G_SpawnString. Raw duplicate pairs survive.
	const entityString_t *Find( int entity, const char *key ) const;
	// G_ParseField writes the destination member once per pair, in source order.
	const entityString_t *LastField( int entity, const char *key, const char *alias = NULL ) const;
	bool FieldNumbers( const entityString_t &field, float *out, int count ) const;
	bool Vector( int entity, const char *key, float out[ 3 ], bool &found ) const;
	bool Scalar( int entity, const char *key, float &out, bool &found ) const;

private:
	const unsigned char	  *data	  = NULL;
	int					   length = 0;
	bool				   valid  = false;
	entitySettings_t	   settings;
	entityDiagnostic_t	   diagnostic;
	idList<entityRecord_t> entities;
	idList<entityPair_t>   pairs;
	int					   position	   = 0;
	int					   entityCount = 0;
	int					   pairCount   = 0;
	bool Fail( entityError_t error );
	bool Step( );
	bool Space( );
	bool Token( entityString_t &out );
	bool Parse( bool store );
	bool Numbers( int entity, const char *key, float *out, int count, bool &found ) const;
};

int FindLevelChange( const entityView_t &entities, const char *map );
// Recognize the retail Kejim Post exit and its paired player touch trigger.
bool IsKejimPostExit( const entityView_t &entities );
} // namespace q3converter
#endif
