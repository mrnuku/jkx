// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_MAP_COVERAGE_H__
#define __Q3_CONVERTER_MAP_COVERAGE_H__

#include "Q3Bsp.h"

namespace q3converter {

struct coverageTriangle_t {
	float points[ 3 ][ 3 ];
	int	  material;
};

struct procNode_t {
	double plane[ 4 ];
	int	   child[ 2 ];
};

struct coverageResult_t {
	double sourceArea  = 0;
	double missingArea = 0;
	// Center and radius of a disc inside the uncovered surface. The radius
	// is a lower bound, not the width of the entire connected hole.
	double point[ 3 ] = { };
	double radius	  = 0;
};

struct coverageNeighbor_t {
	const char *kind	 = "none";
	double		distance = -1;
};

class mapCoverage_t {
public:
	// Takes ownership of the target triangles and reorders them spatially.
	bool Build( idList<coverageTriangle_t> &targets, const bspSettings_t &limits, uint64_t &remainingWork );
	// A false return means the result is incomplete (invalid coordinates,
	// exhausted budget or cancellation). Empty source triangles have zero area.
	bool Measure( const coverageTriangle_t &source, const bspSettings_t &limits, uint64_t &remainingWork,
				  coverageResult_t &out, bool twoSided = false, const idList<procNode_t> *areas = nullptr ) const;
	uint64_t MemoryBytes( ) const;
	bool Inspect( const coverageTriangle_t &source, const double *point, const bspPlane_t *brushPlane, bool twoSided,
				  const bspSettings_t &limits, uint64_t &work, coverageNeighbor_t &out,
				  const idList<procNode_t> *compiledAreas = nullptr ) const;

private:
	struct node_t {
		float minimum[ 3 ];
		float maximum[ 3 ];
		int	  first;
		int	  count;
		int	  escape;
	};

	bool BuildNode( int first, int count, int depth, const bspSettings_t &limits, uint64_t &remainingWork );
	idList<coverageTriangle_t> triangles;
	idList<node_t>			   nodes;
};

} // namespace q3converter
#endif
