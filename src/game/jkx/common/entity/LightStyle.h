// Copyright (C) 2026 JKX
#pragma once

#include "../../entity/LightStylePolicy.h"

namespace jkx {

inline const char *LightStylePattern( const idDict &world, int style, int channel ) {
	if ( !ValidLightStyle( style ) || channel < 0 || channel >= 3 ) {
		return "";
	}
	// A switch writes a snapshot of its source pattern. Even an empty
	// configstring overrides the worldspawn pattern and samples as white.
	char key[ 32 ];
	idStr::snPrintf( key, sizeof( key ), "switched_%d%c", style, "rgb"[ channel ] );
	const char *pattern = world.GetString( key, NULL );
	if ( pattern ) {
		return pattern;
	}
	const char *fallback = DefaultLightStyle( style, channel );
	if ( !WorldLightStyle( style ) ) {
		return fallback;
	}
	idStr::snPrintf( key, sizeof( key ), "ls_%d%c", style, "rgb"[ channel ] );
	return world.GetString( key, fallback );
}

} // namespace jkx
