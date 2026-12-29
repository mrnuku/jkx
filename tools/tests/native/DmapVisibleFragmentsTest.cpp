// Copyright (C) 2026 JKX
#include <cmath>
#include <cstdio>
#include <cstring>
#ifdef _MSC_VER
#include <malloc.h>
#else
#define _alloca __builtin_alloca
#endif

#define ID_INLINE inline

namespace idMath {
inline float InvSqrt( float x ) {
	return 1.0f / std::sqrt( x );
}
}

struct idVec3 {
	float x, y, z;

	idVec3 operator-( const idVec3 &b ) const {
		return { x - b.x, y - b.y, z - b.z };
	}

	float operator*( const idVec3 &b ) const {
		return x * b.x + y * b.y + z * b.z;
	}

	bool operator==( const idVec3 &b ) const {
		return x == b.x && y == b.y && z == b.z;
	}

	idVec3 Cross( const idVec3 &b ) const {
		return { y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x };
	}

	float Normalize( );
};

struct idVec5 {
	idVec3 xyz;
	float  s, t;

	const idVec3 &ToVec3( ) const {
		return xyz;
	}
};

struct idWinding {
	int	   numPoints;
	idVec5 p[ 16 ];

	idVec5 &operator[]( int i ) {
		return p[ i ];
	}

	void SetNumPoints( int n ) {
		numPoints = n;
	}

	int GetNumPoints( ) const {
		return numPoints;
	}

	bool EnsureAlloced( int n, bool ) const {
		return n <= 16;
	}

	void AddToConvexHull( const idWinding *, const idVec3 &, float epsilon = 0.1f );
};

// @PRODUCTION@

static float Area( const idWinding &w ) {
	float twiceArea = 0;
	for ( int i = 0; i < w.numPoints; ++i ) {
		twiceArea -= w.p[ i ].xyz.Cross( w.p[ ( i + 1 ) % w.numPoints ].xyz ).z;
	}
	return twiceArea * 0.5f;
}

int main( ) {
	const idVec3 up = { 0, 0, 1 };
	const idVec5 a = { }, b = { { 0, 16, 0 }, 0, 0 }, c = { { 8, 16, 0 }, 0, 0 }, d = { { 8, 0, 0 }, 0, 0 };
	idWinding	 left = { 6, { a, b, b, c, d, a } };
	left[ 2 ].s		  = 1;
	idWinding right	  = { 4, { { { 16, 0, 0 }, 0, 0 }, d, c, { { 16, 16, 0 }, 0, 0 } } };
	// Without cleanup the duplicate creates a false back-to-front transition.
	idWinding control = left;
	control.AddToConvexHull( &right, up );
	if ( Area( control ) == 256 || !PrepareVisibleFragment( left ) || left.numPoints != 4 ) {
		return 1;
	}
	left.AddToConvexHull( &right, up );
	if ( Area( left ) != 256 || left.numPoints != 4 ) {
		return 2;
	}
	const float delta	= 1.0f / 64;
	idWinding	clipped = { 5, { a, { { 0, 16 - delta, 0 }, 0, 0 }, { { delta, 16, 0 }, 0, 0 }, c, d } };
	if ( !PrepareVisibleFragment( clipped ) || clipped.numPoints != 5 ) {
		return 3;
	}
	clipped.AddToConvexHull( &right, up );
	if ( Area( clipped ) != 256 - delta * delta * 0.5f || clipped.numPoints != 5 ) {
		return 4;
	}
	idWinding line = { 4, { a, b, b, a } };
	if ( PrepareVisibleFragment( line ) ) {
		return 5;
	}
	std::puts( "dmap visible fragments passed, including the uncleaned control" );
}
