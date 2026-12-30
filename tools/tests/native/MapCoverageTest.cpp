// Copyright (C) 2026 JKX
#include "src/tools/q3converter/MapCoverage.h"
#include <math.h>
#include <stdio.h>

using namespace q3converter;

static bool Cancel( void * ) {
	return true;
}

static bool Near( double actual, double expected ) {
	return fabs( actual - expected ) < 1e-8;
}

int main( ) {
	bspSettings_t			   limits;
	uint64_t				   work = limits.maximumReferences;
	idList<coverageTriangle_t> targets;
	mapCoverage_t			   index;
	coverageResult_t		   result;
	const coverageTriangle_t   source = { { { 0, 0, 0 }, { 8, 0, 0 }, { 0, 8, 0 } }, 17 };
	// Only the far corner is exposed. A test at the incenter alone misses it.
	idList<procNode_t> areas;
	areas.Append( { { 1, 0, 0, -6 }, { -1, 0 } } );
	if ( !index.Measure( source, limits, work, result, false, &areas ) || !Near( result.missingArea, 2 ) ||
		 result.point[ 0 ] <= 6 ) {
		fprintf( stderr, "Area clipping discarded an exposed corner\n" );
		return 1;
	}
	areas[ 0 ] = { { 0, 0, 1, 0 }, { -1, 0 } };
	if ( !index.Measure( source, limits, work, result, false, &areas ) || result.missingArea ||
		 !index.Measure( source, limits, work, result, true, &areas ) || !Near( result.missingArea, 32 ) ) {
		fprintf( stderr, "Water must include the opposite side exactly once\n" );
		return 1;
	}
	const coverageTriangle_t left  = { { { 0, 0, 0 }, { 6, 0, 0 }, { 0, 6, 0 } }, 17 };
	const coverageTriangle_t right = { { { 2, 0, 0 }, { 8, 0, 0 }, { 2, 6, 0 } }, 17 };

	// Two area-18 triangles intersect over 8 square units. Counting the
	// overlap or a duplicated target twice would conceal the missing 4.
	targets.Append( left );
	targets.Append( right );
	targets.Append( left );
	if ( !index.Build( targets, limits, work ) || targets.Num( ) || !index.Measure( source, limits, work, result ) ||
		 !Near( result.sourceArea, 32 ) || !Near( result.missingArea, 4 ) || !( result.radius > 0 ) ||
		 !( result.point[ 0 ] < 2 && result.point[ 0 ] + result.point[ 1 ] > 6 &&
			result.point[ 0 ] + result.point[ 1 ] < 8 ) ) {
		fprintf( stderr, "Overlapping coverage hid a gap or returned a sample outside it\n" );
		return 1;
	}

	// Remove each corner, leaving a hole with no source vertex inside.
	const coverageTriangle_t corners[] = { { { { 0, 0, 0 }, { 4, 0, 0 }, { 0, 4, 0 } }, 17 },
										   { { { 4, 0, 0 }, { 8, 0, 0 }, { 4, 4, 0 } }, 17 },
										   { { { 0, 4, 0 }, { 4, 4, 0 }, { 0, 8, 0 } }, 17 } };
	for ( const coverageTriangle_t &tri : corners ) {
		targets.Append( tri );
	}
	if ( !index.Build( targets, limits, work ) || !index.Measure( source, limits, work, result ) ||
		 !Near( result.missingArea, 8 ) || !( result.radius > 0 ) || result.point[ 0 ] + result.radius > 4 + 1e-8 ||
		 result.point[ 1 ] + result.radius > 4 + 1e-8 ||
		 result.point[ 0 ] + result.point[ 1 ] - sqrt( 2.0 ) * result.radius < 4 - 1e-8 ||
		 !Near( result.point[ 2 ], 0 ) ) {
		fprintf( stderr, "Interior triangle gap area or incenter is wrong\n" );
		return 1;
	}

	// A neighboring face can explain one sample without covering the gap.
	coverageNeighbor_t neighbor;
	const double	   edgePoint[]	= { 3.75, 1, 0 };
	const double	   planePoint[] = { 1, 1, 0 };
	const bspPlane_t   plane		= { { 0, 0, -1 }, 0 };
	if ( !index.Inspect( source, edgePoint, &plane, false, limits, work, neighbor ) ||
		 strcmp( neighbor.kind, "edge" ) || !Near( neighbor.distance, 0.25 ) ||
		 !index.Inspect( source, planePoint, &plane, false, limits, work, neighbor ) ||
		 strcmp( neighbor.kind, "brush-plane" ) || !Near( neighbor.distance, 0 ) ||
		 !index.Inspect( source, result.point, &plane, false, limits, work, neighbor ) || neighbor.distance >= 0 ||
		 !Near( result.missingArea, 8 ) ) {
		fprintf( stderr, "Nearby edge, matching plane or open sample misclassified\n" );
		return 1;
	}

	// The tilted neighbor is in front at x=1, behind at x=3 and
	// cannot replace the original material.
	const coverageTriangle_t slope	  = { { { 0, 0, -0.1f }, { 8, 0, 0.3f }, { 0, 8, -0.1f } }, 18 };
	const double			 behind[] = { 3, 1, 0 };
	targets.Append( slope );
	if ( !index.Build( targets, limits, work ) || !index.Measure( source, limits, work, result ) ||
		 !Near( result.missingArea, 32 ) ||
		 !index.Inspect( source, planePoint, &plane, false, limits, work, neighbor ) ||
		 strcmp( neighbor.kind, "crossing" ) || !Near( neighbor.distance, 0.05 ) ||
		 !index.Inspect( source, behind, &plane, false, limits, work, neighbor ) || neighbor.distance >= 0 ) {
		fprintf( stderr, "Crossing surface changed coverage or concealed an open sample\n" );
		return 1;
	}

	// A flat surface between a buried cap and the exterior probe can
	// explain a missing sample only when the compiled leaf agrees.
	idList<procNode_t> solidTree;
	const procNode_t   boundary = { { 1, 0, 0, -2 }, { -1, 0 } };
	solidTree.Append( boundary );
	if ( !index.Inspect( source, planePoint, nullptr, false, limits, work, neighbor, &solidTree ) ||
		 strcmp( neighbor.kind, "crossing" ) || !Near( neighbor.distance, 0.05 ) ) {
		return 1;
	}
	solidTree[ 0 ].child[ 1 ] = -1;
	if ( !index.Inspect( source, planePoint, nullptr, false, limits, work, neighbor, &solidTree ) ||
		 neighbor.distance >= 0 ) {
		return 1;
	}

	// A shoreline can cross the front probe, but only a sealed reverse
	// side distinguishes that case from an exposed two-sided opening.
	solidTree[ 0 ] = { { 0, 0, -1, -0.05 }, { -1, 0 } };
	if ( !index.Inspect( source, planePoint, &plane, true, limits, work, neighbor, &solidTree ) ||
		 strcmp( neighbor.kind, "crossing" ) || !Near( neighbor.distance, 0.05 ) )
		return 1;
	solidTree[ 0 ].plane[ 2 ] = 1;
	if ( !index.Inspect( source, planePoint, &plane, true, limits, work, neighbor, &solidTree ) ||
		 neighbor.distance >= 0 )
		return 1;

	// A merged target can tilt away from the source well beyond the
	// overlapping region. This also covers same-winding water from below.
	const coverageTriangle_t merged = { { { 0, 0, 0 }, { 128, 0, 1 }, { 0, 128, 0 } }, 17 };
	targets.Append( merged );
	if ( !index.Build( targets, limits, work ) || !index.Measure( source, limits, work, result ) ||
		 !Near( result.missingArea, 0 ) || !index.Measure( source, limits, work, result, true, &areas ) ||
		 !Near( result.missingArea, 0 ) ) {
		fprintf( stderr, "Distant off-plane vertex discarded local coverage\n" );
		return 1;
	}

	// z = x/16 - 1/4. Only the strip 2.4 <= x <= 5.6 qualifies.
	const coverageTriangle_t strip = { { { 0, 0, -0.25f }, { 8, 0, 0.25f }, { 0, 8, -0.25f } }, 17 };
	targets.Append( strip );
	if ( !index.Build( targets, limits, work ) || !index.Measure( source, limits, work, result ) ||
		 !Near( result.missingArea, 19.2 ) ) {
		fprintf( stderr, "Geometry outside the plane tolerance concealed a gap\n" );
		return 1;
	}

	// All three targets project across the entire source, but clipping at
	// height +/-0.1 must recover just the three corners tested above.
	const coverageTriangle_t slopes[] = { { { { 0, 0, 0 }, { 10, 0, 0.25f }, { 0, 10, 0.25f } }, 17 },
										  { { { -2, 0, -0.25f }, { 8, 0, 0 }, { -2, 10, -0.25f } }, 17 },
										  { { { 0, -2, 0.25f }, { 10, -2, 0.25f }, { 0, 8, 0 } }, 17 } };
	for ( const coverageTriangle_t &tri : slopes ) {
		targets.Append( tri );
	}
	if ( !index.Build( targets, limits, work ) || !index.Measure( source, limits, work, result ) ||
		 !Near( result.missingArea, 8 ) || !( result.radius > 0 ) || result.point[ 0 ] >= 4 || result.point[ 1 ] >= 4 ||
		 result.point[ 0 ] + result.point[ 1 ] <= 4 ) {
		fprintf( stderr, "Slab clipping lost an interior hole\n" );
		return 1;
	}

	// Force multiple index levels with disjoint geometry, then split the
	// source across two targets slightly displaced by the compiler's snap.
	for ( int i = 0; i < 96; ++i ) {
		coverageTriangle_t farTri = source;
		for ( int j = 0; j < 3; ++j ) {
			farTri.points[ j ][ 0 ] += float( 32 * ( i - 48 ) + 16 );
		}
		targets.Append( farTri );
	}
	const coverageTriangle_t splitA = { { { 0, 0, 0.03125f }, { 8, 0, 0.03125f }, { 4, 4, 0.03125f } }, 17 };
	const coverageTriangle_t splitB = { { { 0, 0, 0 }, { 4, 4, 0 }, { 0, 8, 0 } }, 17 };
	targets.Append( splitA );
	targets.Append( splitB );
	if ( !index.Build( targets, limits, work ) || !index.Measure( source, limits, work, result ) ||
		 !Near( result.missingArea, 0 ) || !Near( result.radius, 0 ) ) {
		fprintf( stderr, "Split target faces left a false hole\n" );
		return 1;
	}

	// The opposite direction of the same comparison models a merged target.
	targets.Append( source );
	if ( !index.Build( targets, limits, work ) || !index.Measure( splitA, limits, work, result ) ||
		 !Near( result.missingArea, 0 ) || !index.Measure( splitB, limits, work, result ) ||
		 !Near( result.missingArea, 0 ) ) {
		fprintf( stderr, "Merged target missed a source face\n" );
		return 1;
	}

	// Shared fan corners can reach the same clip line from opposite
	// directions with slightly different roundoff in the local frame.
	const coverageTriangle_t tilted		= { { { 0, 23, 0 }, { 256, 0, 0 }, { 100, 256, 0 } }, 17 };
	const float				 rim[][ 2 ] = { { 400, 127 },  { 260, 387 },  { -60, 387 }, { -200, 127 },
											{ -60, -133 }, { 260, -133 }, { 400, 127 } };
	for ( int i = 0; i < 6; ++i ) {
		const coverageTriangle_t tile = {
			{ { 101, 127, 0 }, { rim[ i ][ 0 ], rim[ i ][ 1 ], 0 }, { rim[ i + 1 ][ 0 ], rim[ i + 1 ][ 1 ], 0 } }, 17 };
		targets.Append( tile );
	}
	if ( !index.Build( targets, limits, work ) || !index.Measure( tilted, limits, work, result ) ||
		 !Near( result.missingArea, 0 ) ) {
		fprintf( stderr, "Roundoff at a shared fan corner interrupted coverage\n" );
		return 1;
	}

	const coverageTriangle_t reverse   = { { { 0, 0, 0 }, { 0, 8, 0 }, { 8, 0, 0 } }, 17 };
	coverageTriangle_t		 unrelated = source;
	unrelated.material				   = 42;
	coverageTriangle_t offset		   = source;
	for ( int j = 0; j < 3; ++j ) {
		offset.points[ j ][ 2 ] = 0.5f;
	}
	targets.Append( reverse );
	targets.Append( unrelated );
	targets.Append( offset );
	if ( !index.Build( targets, limits, work ) || !index.Measure( source, limits, work, result ) ||
		 !Near( result.missingArea, 32 ) || !index.Measure( source, limits, work, result, true ) ||
		 !Near( result.missingArea, 0 ) ) {
		fprintf( stderr, "Winding, material or plane filtering failed\n" );
		return 1;
	}

	const coverageTriangle_t inclined = { { { 32768, 0, 1 }, { 32771, 0, 5 }, { 32768, 8, 1 } }, 17 };
	if ( !index.Measure( inclined, limits, work, result ) || !Near( result.missingArea, 20 ) ||
		 !Near( result.point[ 2 ] - 1, 4 * ( result.point[ 0 ] - 32768 ) / 3 ) ) {
		fprintf( stderr, "Tilted face lost world-space area or sample position\n" );
		return 1;
	}
	uint64_t empty = 0;
	if ( index.Measure( source, limits, empty, result ) || result.missingArea != 0 || result.radius != 0 ) {
		fprintf( stderr, "Exhausted query leaked an earlier result\n" );
		return 1;
	}
	limits.cancelled = Cancel;
	if ( index.Measure( source, limits, work, result ) ) {
		fprintf( stderr, "Cancelled query succeeded\n" );
		return 1;
	}
	limits.cancelled   = NULL;
	limits.memoryLimit = index.MemoryBytes( );
	if ( index.Measure( source, limits, work, result ) ) {
		fprintf( stderr, "Query ignored scratch memory budget\n" );
		return 1;
	}
	targets.Append( source );
	limits.memoryLimit = 0;
	if ( index.Build( targets, limits, work ) || targets.Num( ) != 1 ) {
		fprintf( stderr, "Index allocation ignored its memory budget\n" );
		return 1;
	}
	printf( "Native map coverage fixtures passed\n" );
	return 0;
}
