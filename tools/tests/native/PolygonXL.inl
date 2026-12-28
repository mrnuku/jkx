// Copyright (C) 2026 JKX
#include "src/game/jkx/entity/GlassPolygon.h"

namespace {
constexpr bool CubeFacesXL( ) {
	int uses[ 8 ] = { };
	for ( int face = 0; face < 6; ++face ) {
		int seen = 0;
		for ( int corner = 0; corner < 4; ++corner ) {
			int index = 0;
			for ( int axis = 0; axis < 3; ++axis ) {
				index |= jkx::CubeCornerJK3MP( face, corner, axis ) << axis;
			}
			if ( ( seen & ( 1 << index ) ) || ( ( index >> ( face / 2 ) ) & 1 ) != face % 2 ) {
				return false;
			}
			seen |= 1 << index;
			++uses[ index ];
		}
	}
	for ( int n : uses ) {
		if ( n != 3 ) {
			return false;
		}
	}
	return true;
}

static_assert( CubeFacesXL( ) );
static_assert( jkx::SaberFragmentJK3MP( 3, 10 ) && jkx::SaberFragmentJK3MP( 4, 9 ) );
static_assert( !jkx::SaberFragmentJK3MP( 2, 0 ) && !jkx::SaberFragmentJK3MP( 4, 9.01f ) );
}
