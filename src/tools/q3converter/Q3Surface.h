// Original mapping of serialized Raven surface metadata to native Q4 feedback.
// Source names/IDs: pinned OpenJK code/game/surfaceflags.h; not Q3 numeric flags.
#ifndef __Q3_CONVERTER_SURFACE_H__
#define __Q3_CONVERTER_SURFACE_H__
#include <stddef.h>
#include "RavenFlags.h"
#include "../../framework/GameDirPolicy.h"

namespace q3converter {
enum nativeSurfaceType_t {
	SURFACE_DEFAULT,
	SURFACE_WOOD,
	SURFACE_METAL,
	SURFACE_STONE,
	SURFACE_GLASS,
	SURFACE_LIQUID,
	SURFACE_FLESH,
	SURFACE_PLASTIC,
	SURFACE_TYPE_COUNT
};

enum nativeSurfaceFlag_t {
	SURFACE_SLICK	   = 1,
	SURFACE_NO_DAMAGE  = 2,
	SURFACE_NO_IMPACT  = 4,
	SURFACE_NO_MARKS   = 8,
	SURFACE_NO_STEPS   = 16,
	SURFACE_FLAG_COUNT = 32
};

struct nativeSurfaceProfile_t {
	nativeSurfaceType_t type  = SURFACE_DEFAULT;
	unsigned int		flags = 0;
};

inline const char *NativeSurfaceName( nativeSurfaceType_t type ) {
	const char *names[ SURFACE_TYPE_COUNT ] = { "", "wood", "metal", "stone", "glass", "liquid", "flesh", "plastic" };
	return type >= SURFACE_DEFAULT && type < SURFACE_TYPE_COUNT ? names[ type ] : NULL;
}

inline const char *NativeSurfaceFlagName( int bit ) {
	const char *names[ 5 ] = { "slick", "nodamage", "noimpact", "noOverlays", "nosteps" };
	return bit >= 0 && bit < 5 ? names[ bit ] : NULL;
}

inline int RavenMaterialId( const char *name ) {
	const char *names[ 32 ] = {
		"none",	  "solidwood", "hollowwood", "solidmetal", "hollowmetal", "shortgrass",	  "longgrass", "dirt",
		"sand",	  "gravel",	   "glass",		 "concrete",   "marble",	  "water",		  "snow",	   "ice",
		"flesh",  "mud",	   "bpglass",	 "dryleaves",  "greenleaves", "fabric",		  "canvas",	   "rock",
		"rubber", "plastic",   "tiles",		 "carpet",	   "plaster",	  "shatterglass", "armor",	   "computer" };
	if ( name == NULL ) {
		return -1;
	}
	for ( int i = 0; i < 32; ++i ) {
		int j = 0;
		while ( name[ j ] != '\0' && names[ i ][ j ] != '\0' &&
				idGameDirPolicy::LowerASCII( static_cast<unsigned char>( name[ j ] ) ) == names[ i ][ j ] ) {
			++j;
		}
		if ( name[ j ] == '\0' && names[ i ][ j ] == '\0' ) {
			return i;
		}
	}
	return -1;
}

inline nativeSurfaceType_t NativeRavenMaterial( int material ) {
	const nativeSurfaceType_t types[ 32 ] = {
		SURFACE_DEFAULT, SURFACE_WOOD,	  SURFACE_WOOD,	   SURFACE_METAL,	SURFACE_METAL,	 SURFACE_DEFAULT,
		SURFACE_DEFAULT, SURFACE_DEFAULT, SURFACE_DEFAULT, SURFACE_STONE,	SURFACE_GLASS,	 SURFACE_STONE,
		SURFACE_STONE,	 SURFACE_LIQUID,  SURFACE_DEFAULT, SURFACE_GLASS,	SURFACE_FLESH,	 SURFACE_DEFAULT,
		SURFACE_GLASS,	 SURFACE_DEFAULT, SURFACE_DEFAULT, SURFACE_DEFAULT, SURFACE_DEFAULT, SURFACE_STONE,
		SURFACE_PLASTIC, SURFACE_PLASTIC, SURFACE_STONE,   SURFACE_DEFAULT, SURFACE_STONE,	 SURFACE_GLASS,
		SURFACE_METAL,	 SURFACE_METAL };
	return material >= 0 && material < 32 ? types[ material ] : SURFACE_DEFAULT;
}

inline nativeSurfaceProfile_t NativeRavenSurface( unsigned int flags ) {
	nativeSurfaceProfile_t result;
	result.type = NativeRavenMaterial( int( flags & raven::MATERIAL_MASK ) );
	if ( ( flags & raven::MATERIAL_MASK ) == 0 && ( flags & raven::SURF_METALSTEPS ) != 0 ) {
		result.type = SURFACE_METAL;
	}
	const unsigned int source[ 5 ] = { raven::SURF_SLICK, raven::SURF_NODAMAGE, raven::SURF_NOIMPACT,
									   raven::SURF_NOMARKS, raven::SURF_NOSTEPS };
	for ( int i = 0; i < 5; ++i ) {
		if ( ( flags & source[ i ] ) != 0 ) {
			result.flags |= 1u << i;
		}
	}
	return result;
}

inline int NativeSurfaceKey( const nativeSurfaceProfile_t &profile ) {
	return int( profile.type ) * SURFACE_FLAG_COUNT + int( profile.flags );
}
} // namespace q3converter
#endif
