// Arena material identities survive conversion even when the map uses multiple declarations per shader.
#ifndef __Q3_CONVERTER_REMAP_H__
#define __Q3_CONVERTER_REMAP_H__
#include "Q3Entities.h"

namespace q3converter {
struct mapRemap_t {
	int	 sourceEntity;
	char value[ 4001 ];
};

inline bool HasShaderRemap( const entityView_t &entities, int i ) {
	const entityString_t *oldName = entities.Find( i, "targetShaderName" );
	const entityString_t *newName = entities.Find( i, "targetShaderNewName" );
	return oldName && oldName->length && newName && newName->length;
}

inline bool RemapWord( const char *word ) {
	if ( !word || !*word ) {
		return false;
	}
	for ( ; *word; ++word ) {
		if ( *word <= 32 || *word > 126 || *word == '"' || *word == '\\' ) {
			return false;
		}
	}
	return true;
}

inline bool BeginRemap( mapRemap_t &row, int sourceEntity, const char *oldName, const char *newName,
						const char *destination ) {
	if ( !RemapWord( oldName ) || !RemapWord( newName ) || !RemapWord( destination ) || strlen( oldName ) >= 64 ||
		 strlen( newName ) >= 64 ||
		 strlen( oldName ) + strlen( newName ) + strlen( destination ) + 2 >= sizeof( row.value ) ) {
		return false;
	}
	row.sourceEntity = sourceEntity;
	idStr::snPrintf( row.value, sizeof( row.value ), "%s %s %s", oldName, newName, destination );
	return true;
}

inline bool AddRemapAlias( mapRemap_t &row, const char *name ) {
	if ( !RemapWord( name ) ) {
		return false;
	}
	// The first three fields are identities, not part of the alias set. A reset
	// still needs the old shader listed even when it's also the destination.
	int	  fields = 0;
	char *end	 = row.value;
	while ( *end ) {
		char *word = end;
		while ( *end && *end != ' ' ) {
			++end;
		}
		if ( fields >= 3 ) {
			const char saved	 = *end;
			*end				 = '\0';
			const bool duplicate = !idStr::Icmp( word, name );
			*end				 = saved;
			if ( duplicate ) {
				return true;
			}
		}
		++fields;
		if ( *end ) {
			++end;
		}
	}
	const size_t length = strlen( name );
	if ( fields < 3 || size_t( end - row.value ) + length + 1 >= sizeof( row.value ) ) {
		return false;
	}
	*end++ = ' ';
	memcpy( end, name, length + 1 );
	return true;
}
}
#endif
