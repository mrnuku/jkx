// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_TRIANGLE_TRACE_H__
#define __Q3_CONVERTER_TRIANGLE_TRACE_H__

#include "Q3Geometry.h"

namespace q3converter {

struct worldTriangleHit_t {
	double fraction	   = 1;
	double normal[ 3 ] = { };
	int	   surface	   = -1;
	int	   triangle	   = -1;
};

struct staticOccluderTriangle_t {
	float points[ 3 ][ 3 ];
};

class worldTriangleTrace_t {
public:
	// World model 0 and optional opaque native triangles already in world space.
	// NULL materials and count zero select a native-only trace when native is supplied.
	bool Build( const bspView_t &bsp, const bool *opaqueMaterials, int materialCount,
				const geometrySettings_t &settings, uint64_t &remainingWork,
				const idList<staticOccluderTriangle_t> *native = NULL );
	bool Trace( const double start[ 3 ], const double end[ 3 ], int ignoredSurface, const bspSettings_t &limits,
				uint64_t &remainingWork, worldTriangleHit_t &out ) const;
	uint64_t MemoryBytes( ) const;

	int TriangleCount( ) const {
		return triangles.Num( );
	}

private:
	struct triangle_t {
		float points[ 3 ][ 3 ];
		int	  surface;
		int	  triangle;
	};

	struct node_t {
		float minimum[ 3 ];
		float maximum[ 3 ];
		int	  first;
		int	  count;
		int	  left;
		int	  right;
	};

	bool Collect( const bspView_t &bsp, const bool *opaqueMaterials, const geometrySettings_t &settings,
				  uint64_t &remainingWork );
	int BuildNode( int first, int count, const bspSettings_t &limits, uint64_t &remainingWork );
	bool ValidHit( const triangle_t &triangle, const double start[ 3 ], const double direction[ 3 ],
				   double nearFraction, worldTriangleHit_t &hit ) const;

	idList<triangle_t> triangles;
	idList<node_t>	   nodes;
};

} // namespace q3converter
#endif
