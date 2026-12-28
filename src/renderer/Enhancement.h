// Copyright (C) 2026 JKX
#pragma once

struct renderEnhancementAPI_t;
const renderEnhancementAPI_t &R_EnhancementAPI( );

inline bool R_EnhancementPath( const char *path ) {
	return path && ( !idStr::Icmpn( path, "textures/jk2/", 13 ) || !idStr::Icmpn( path, "textures/jk3/", 13 ) ||
					 !idStr::Icmpn( path, "textures/jkx/", 13 ) || !idStr::Icmpn( path, "textures/pbrlab/", 16 ) );
}
