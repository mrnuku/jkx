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
	SURFACE_REFLECT			   = 32,
	SURFACE_FLAG_BITS		   = 6,
	SURFACE_FLAG_COUNT		   = 1 << SURFACE_FLAG_BITS,
	SURFACE_BASE_PROFILE_COUNT = SURFACE_TYPE_COUNT * SURFACE_REFLECT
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
	const char *names[ SURFACE_FLAG_BITS ] = { "slick", "nodamage", "noimpact", "noOverlays", "nosteps", "bounce" };
	return bit >= 0 && bit < SURFACE_FLAG_BITS ? names[ bit ] : NULL;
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
	const unsigned int source[ SURFACE_FLAG_BITS ] = { raven::SURF_SLICK,	 raven::SURF_NODAMAGE,
													   raven::SURF_NOIMPACT, raven::SURF_NOMARKS,
													   raven::SURF_NOSTEPS,	 raven::SURF_FORCEFIELD };
	for ( int i = 0; i < SURFACE_FLAG_BITS; ++i ) {
		if ( ( flags & source[ i ] ) != 0 ) {
			result.flags |= 1u << i;
		}
	}
	return result;
}

inline int NativeSurfaceKey( const nativeSurfaceProfile_t &profile ) {
	// Keep the prior numeric keys for surfaces without the reflection flag.
	return int( profile.type ) * SURFACE_REFLECT + int( profile.flags & ( SURFACE_REFLECT - 1 ) ) +
		   ( ( profile.flags & SURFACE_REFLECT ) != 0 ? SURFACE_BASE_PROFILE_COUNT : 0 );
}

inline nativeSurfaceProfile_t NativeSurfaceFromKey( int key ) {
	nativeSurfaceProfile_t profile;
	profile.type  = nativeSurfaceType_t( key % SURFACE_BASE_PROFILE_COUNT / SURFACE_REFLECT );
	profile.flags = unsigned( key % SURFACE_REFLECT ) | ( key >= SURFACE_BASE_PROFILE_COUNT ? SURFACE_REFLECT : 0 );
	return profile;
}
} // namespace q3converter
#endif
