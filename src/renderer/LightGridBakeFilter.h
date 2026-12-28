// Copyright (C) 2026 JKX
// Capture-local handle admission shared by the renderer and its fixtures.
#pragma once

inline bool LightGridBakeExcludesHandle( const void *owner, const void *world, int handle,
										 const unsigned char *excluded, int count ) {
	return owner != nullptr && owner == world && ( handle < 0 || handle >= count || excluded[ handle ] != 0 );
}
