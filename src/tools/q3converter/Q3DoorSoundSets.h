// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_DOOR_SOUND_SETS_H__
#define __Q3_CONVERTER_DOOR_SOUND_SETS_H__

#include "../../idlib/Str.h"
#include "../../idlib/containers/HashIndex.h"
#include "../../idlib/containers/List.h"

namespace q3converter {

constexpr int MAX_DOOR_SOUND_FILE_BYTES = 1024 * 1024;
constexpr int DOOR_SOUND_CUE_COUNT		= 3;

struct doorSoundSet_t {
	idStr name;
	idStr samples[ DOOR_SOUND_CUE_COUNT ];
	bool  complete = false;
};

class doorSoundLibrary_t {
public:
	bool Open( const char *data, int size, bool lastDefinitionWins = false );
	const doorSoundSet_t *Find( const char *name ) const;

private:
	int FindIndex( const char *name ) const;

	idList<doorSoundSet_t> sets;
	idHashIndex			   index;
};

} // namespace q3converter

#endif
