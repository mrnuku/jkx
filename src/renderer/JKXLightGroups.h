#ifndef __JKX_LIGHT_GROUPS_H__
#define __JKX_LIGHT_GROUPS_H__

#include <string.h>

enum jkxLightGroup_t {
	JKX_LIGHT_UNTAGGED,
	JKX_LIGHT_SURFACE,
	JKX_LIGHT_SUBGROUP,
	JKX_LIGHT_BAKE_POINT
};

static inline bool JKXLightPrefix( const char *text, const char *prefix ) {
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

static inline jkxLightGroup_t JKXClassifyLight( const char *material ) {
	if ( material == NULL || !JKXLightPrefix( material, "lights/jkx/" ) ) {
		return JKX_LIGHT_UNTAGGED;
	}
	const char *leaf = strrchr( material, '/' ) + 1;
	if ( JKXLightPrefix( leaf, "jkx_surface_light_" ) ) {
		return JKX_LIGHT_SURFACE;
	}
	if ( strlen( leaf ) == 16 && JKXLightPrefix( leaf, "jkx_sublight_fit" ) ) {
		return JKX_LIGHT_SUBGROUP;
	}
	if ( strlen( leaf ) == 14 && JKXLightPrefix( leaf, "jkx_bake_point" ) ) {
		return JKX_LIGHT_BAKE_POINT;
	}
	return JKX_LIGHT_UNTAGGED;
}

static inline bool JKXLightVisible( jkxLightGroup_t group, bool surface, bool untagged, bool subgroup, bool bake ) {
	if ( group == JKX_LIGHT_BAKE_POINT ) {
		return bake;
	}
	if ( bake ) {
		return true;
	}
	if ( group == JKX_LIGHT_SURFACE ) {
		return surface;
	}
	if ( group == JKX_LIGHT_SUBGROUP ) {
		return subgroup;
	}
	return untagged;
}

#endif
