// Copyright (C) 2026 JKX
#pragma once

#include "Q3Entities.h"

namespace q3converter {
// Initial rotation uses the native turn fraction. Raven advances the
// separate delta in degrees per 100 ms on frames passing the near cull.
inline void RunnerRotationText( char ( &text )[ 96 ], const float delta[ 2 ], bool academy, bool multiplayer ) {
	if ( !delta[ 0 ] && !delta[ 1 ] ) {
		text[ 0 ] = '\0';
		return;
	}
	const int first		   = delta[ 0 ] <= delta[ 1 ] ? 0 : 1;
	const int nearDistance = !multiplayer ? 16 : academy ? 4 : 12;
	idStr::snPrintf( text, sizeof( text ), "ravenRotationDelta %.9g %.9g %d\nravenRotationNear %d\n", delta[ first ],
					 delta[ 1 - first ], int( academy && multiplayer ), nearDistance );
}
} // namespace q3converter
