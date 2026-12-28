// Copyright (C) 2026 JKX
#ifndef __LIGHT_GROUPS_H__
#define __LIGHT_GROUPS_H__

#include <string.h>

enum lightGroup_t {
	LIGHT_UNTAGGED,
	LIGHT_SURFACE,
	LIGHT_SURFACE_DETAIL_2,
	LIGHT_SURFACE_DETAIL_3,
	LIGHT_SUBGROUP,
	LIGHT_BAKE_POINT,
	LIGHT_LIVE_DIRECT
};

static inline bool LightPrefix( const char *text, const char *prefix ) {
	while ( *prefix != '\0' ) {
		char value = *text++;
		if ( value >= 'A' && value <= 'Z' ) {
			value = char( value + 'a' - 'A' );
		}
		if ( value != *prefix++ ) {
			return false;
		}
	}
	return true;
}

static inline bool GeneratedLight( const char *material ) {
	return material != NULL && ( LightPrefix( material, "lights/jk2/" ) || LightPrefix( material, "lights/jk3/" ) ||
								 LightPrefix( material, "lights/jkx/" ) );
}

static inline lightGroup_t ClassifyLight( const char *material, const char *description = NULL ) {
	if ( !GeneratedLight( material ) ) {
		return LIGHT_UNTAGGED;
	}
	const char *leaf = strrchr( material, '/' ) + 1;
	if ( LightPrefix( leaf, "surface_light_" ) ) {
		if ( description != NULL && strcmp( description, "JKX surface detail 2" ) == 0 ) {
			return LIGHT_SURFACE_DETAIL_2;
		}
		if ( description != NULL && strcmp( description, "JKX surface detail 3" ) == 0 ) {
			return LIGHT_SURFACE_DETAIL_3;
		}
		return LIGHT_SURFACE;
	}
	if ( LightPrefix( leaf, "fixture_" ) && leaf[ 8 ] >= '0' && leaf[ 8 ] <= '9' ) {
		return LIGHT_SURFACE;
	}
	if ( strlen( leaf ) == sizeof( "sublight_fit" ) - 1 && LightPrefix( leaf, "sublight_fit" ) ) {
		return LIGHT_SUBGROUP;
	}
	if ( strlen( leaf ) == sizeof( "bake_point" ) - 1 && LightPrefix( leaf, "bake_point" ) ) {
		return LIGHT_BAKE_POINT;
	}
	if ( strlen( leaf ) == sizeof( "live_direct" ) - 1 && LightPrefix( leaf, "live_direct" ) ) {
		return LIGHT_LIVE_DIRECT;
	}
	return LIGHT_UNTAGGED;
}

static inline bool LightVisible( lightGroup_t group, int surfaceDetail, bool untagged, bool subgroup, bool bake,
								 bool sweep = false ) {
	if ( group == LIGHT_LIVE_DIRECT ) {
		return !bake && ( sweep || untagged );
	}
	if ( sweep ) {
		return true;
	}
	if ( group == LIGHT_BAKE_POINT ) {
		return bake;
	}
	if ( bake ) {
		return true;
	}
	if ( group == LIGHT_SURFACE ) {
		return surfaceDetail >= 1;
	}
	if ( group == LIGHT_SURFACE_DETAIL_2 ) {
		return surfaceDetail >= 2;
	}
	if ( group == LIGHT_SURFACE_DETAIL_3 ) {
		return surfaceDetail >= 3;
	}
	if ( group == LIGHT_SUBGROUP ) {
		return subgroup;
	}
	return untagged;
}

#endif
