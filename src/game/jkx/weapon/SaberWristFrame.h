// Copyright (C) 2026 JKX
#pragma once

#include <math.h>

namespace jkx {

// G2_ProcessSurfaceBolt2 uses vertex order, independent of the mesh winding.
// The shortest side (2 to 0) is X. Orthogonalize the longest (0 to 1)
// against it after skinning, matching the converter's rigid hand frame.
inline bool SaberWristBasis( const idVec3 ( &points )[ 3 ], idVec3 ( &basis )[ 3 ] ) {
	float xx = 0.0f;
	float xy = 0.0f;
	for ( int i = 0; i < 3; ++i ) {
		basis[ 0 ][ i ] = points[ 0 ][ i ] - points[ 2 ][ i ];
		basis[ 1 ][ i ] = points[ 1 ][ i ] - points[ 0 ][ i ];
		xx += basis[ 0 ][ i ] * basis[ 0 ][ i ];
		xy += basis[ 0 ][ i ] * basis[ 1 ][ i ];
	}
	if ( !( xx > 1e-12f ) ) {
		return false;
	}
	float yy = 0.0f;
	for ( int i = 0; i < 3; ++i ) {
		basis[ 1 ][ i ] -= basis[ 0 ][ i ] * ( xy / xx );
		yy += basis[ 1 ][ i ] * basis[ 1 ][ i ];
	}
	if ( !( yy > 1e-12f ) ) {
		return false;
	}
	const float inverseX = 1.0f / sqrtf( xx );
	const float inverseY = 1.0f / sqrtf( yy );
	for ( int i = 0; i < 3; ++i ) {
		basis[ 0 ][ i ] *= inverseX;
		basis[ 1 ][ i ] *= inverseY;
	}
	for ( int i = 0; i < 3; ++i ) {
		const int j		= ( i + 1 ) % 3;
		const int k		= ( i + 2 ) % 3;
		basis[ 2 ][ i ] = basis[ 0 ][ j ] * basis[ 1 ][ k ] - basis[ 0 ][ k ] * basis[ 1 ][ j ];
	}
	return true;
}

} // namespace jkx
