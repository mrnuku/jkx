// Copyright (C) 2026 JKX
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

// Extra feedback survives material collapse without changing Q4's response
// type (e.g. hollow metal still reflects and collides exactly like metal).
enum surfaceStep_t {
	STEP_NATIVE,
	STEP_PIPE,
	STEP_GRASS,
	STEP_DIRT,
	STEP_SAND,
	STEP_GRAVEL,
	STEP_SNOW,
	STEP_MUD,
	STEP_RUG,
	STEP_STONE,
	STEP_COUNT
};

constexpr int SURFACE_NATIVE_COUNT	 = int( SURFACE_TYPE_COUNT ) * SURFACE_FLAG_COUNT;
constexpr int SURFACE_FEEDBACK_COUNT = SURFACE_NATIVE_COUNT + ( int( STEP_COUNT ) - 1 ) * SURFACE_FLAG_COUNT;
constexpr int SURFACE_PROFILE_COUNT	 = 2 * SURFACE_FEEDBACK_COUNT;

inline surfaceStep_t RavenSurfaceStep( int material ) {
	switch ( material ) {
		case 4:
			return STEP_PIPE;
		case 5:
		case 6:
			return STEP_GRASS;
		case 7:
			return STEP_DIRT;
		case 8:
			return STEP_SAND;
		case 9:
			return STEP_GRAVEL;
		case 14:
			return STEP_SNOW;
		case 17:
			return STEP_MUD;
		case 21:
		case 22:
		case 27:
			return STEP_RUG;
		case 30:
		case 31:
			return STEP_STONE;
		default:
			return STEP_NATIVE;
	}
}

inline const char *SurfaceStepDescription( surfaceStep_t step ) {
	const char *names[ STEP_COUNT ] = { "",
										"jkx_step_pipe",
										"jkx_step_grass",
										"jkx_step_dirt",
										"jkx_step_sand",
										"jkx_step_gravel",
										"jkx_step_snow",
										"jkx_step_mud",
										"jkx_step_rug",
										"jkx_step_stone" };
	return names[ step ];
}

struct nativeSurfaceProfile_t {
	surfaceStep_t		step	   = STEP_NATIVE;
	bool				metalSteps = false;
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
	result.metalSteps = ( flags & raven::SURF_METALSTEPS ) != 0;
	result.step = RavenSurfaceStep( int( flags & raven::MATERIAL_MASK ) );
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

inline int NativeSurfaceKey( const nativeSurfaceProfile_t &profile, bool steps = true ) {
	// Keep the established keys for Outcast's untyped metalsteps and
	// Academy's typed metal. The flag is independent of the material.
	const bool expected = !steps && profile.type == SURFACE_METAL;
	const int  extra	= expected != profile.metalSteps ? SURFACE_FEEDBACK_COUNT : 0;
	if ( steps && profile.step != STEP_NATIVE ) {
		return extra + SURFACE_NATIVE_COUNT + ( int( profile.step ) - 1 ) * SURFACE_FLAG_COUNT + int( profile.flags );
	}
	// Keep the prior numeric keys for surfaces without the reflection flag.
	return extra + int( profile.type ) * SURFACE_REFLECT + int( profile.flags & ( SURFACE_REFLECT - 1 ) ) +
		   ( ( profile.flags & SURFACE_REFLECT ) != 0 ? SURFACE_BASE_PROFILE_COUNT : 0 );
}

inline nativeSurfaceProfile_t NativeSurfaceFromKey( int key, bool steps = true ) {
	nativeSurfaceProfile_t profile;
	const bool			   extra = key >= SURFACE_FEEDBACK_COUNT;
	if ( extra ) {
		key -= SURFACE_FEEDBACK_COUNT;
	}
	if ( key >= SURFACE_NATIVE_COUNT && key < SURFACE_FEEDBACK_COUNT ) {
		profile.step  = surfaceStep_t( ( key - SURFACE_NATIVE_COUNT ) / SURFACE_FLAG_COUNT + 1 );
		profile.flags = unsigned( key % SURFACE_FLAG_COUNT );
		if ( profile.step == STEP_PIPE || profile.step == STEP_STONE ) {
			profile.type = SURFACE_METAL;
		} else if ( profile.step == STEP_GRAVEL ) {
			profile.type = SURFACE_STONE;
		}
		profile.metalSteps = extra;
		return profile;
	}
	profile.type  = nativeSurfaceType_t( key % SURFACE_BASE_PROFILE_COUNT / SURFACE_REFLECT );
	profile.flags = unsigned( key % SURFACE_REFLECT ) | ( key >= SURFACE_BASE_PROFILE_COUNT ? SURFACE_REFLECT : 0 );
	profile.metalSteps = extra != ( !steps && profile.type == SURFACE_METAL );
	return profile;
}

inline const char *MetalStepDescription( const nativeSurfaceProfile_t &profile ) {
	if ( profile.metalSteps == ( profile.type == SURFACE_METAL ) ) {
		return "";
	}
	return profile.metalSteps ? "jkx_metalsteps" : "jkx_plainsteps";
}
} // namespace q3converter
#endif
