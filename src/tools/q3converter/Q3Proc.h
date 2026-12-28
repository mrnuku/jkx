// Copyright (C) 2026 JKX
// Bounded ownership queries for the native dmap PROC area tree.
#ifndef __Q3_CONVERTER_PROC_H__
#define __Q3_CONVERTER_PROC_H__

#include "Q3Bsp.h"

class idFile;

namespace q3converter {

struct procAreaBounds_t {
	float minimum[ 3 ] = { };
	float maximum[ 3 ] = { };
	bool  hasVertices  = false;

	bool AddVertex( const float point[ 3 ] );
};

struct procAreaNode_t {
	float plane[ 4 ];	 // Native idPlane coefficients: normal dot point + d.
	int	  children[ 2 ]; // Zero is solid; negative is -1 - area.
};

enum procAreaError_t {
	PROC_AREA_OK,
	PROC_AREA_BAD_FILE,
	PROC_AREA_BAD_HEADER,
	PROC_AREA_STALE_GEOMETRY,
	PROC_AREA_BAD_TREE,
	PROC_AREA_DEPTH_LIMIT,
	PROC_AREA_MEMORY_LIMIT,
	PROC_AREA_WORK_LIMIT,
	PROC_AREA_CANCELLED,
	PROC_AREA_BAD_QUERY,
	PROC_AREA_FRAGMENT_LIMIT
};

struct procAreaDiagnostic_t {
	procAreaError_t error	   = PROC_AREA_OK;
	int				sourceNode = -1;
	int				depth	   = 0;
};

struct procAreaExit_t {
	bool   hit		   = false;
	double fraction	   = 1;
	int	   area		   = -1;
	double normal[ 3 ] = { };
	double point[ 3 ]  = { };
};

struct procAreaContainment_t {
	bool   contained  = false;
	int	   area		  = -1;
	double point[ 3 ] = { };
};

class procAreaView_t {
public:
	static const int MAX_AREAS = 4096;
	static const int MAX_NODES = 1000000;
	static const int SOLID	   = -1;
	static const int INVALID   = -2;

	// On success takes ownership of a validated native node table. On failure
	// the view is empty and the input is unchanged.
	bool Adopt( idList<procAreaNode_t> &source, int areaCount, const bspSettings_t &limits, uint64_t &remainingWork,
				procAreaDiagnostic_t &diagnostic );
	void Clear( );
	int AreaAt( const double point[ 3 ] ) const;
	// Starting in owner, return the first exit into another area or solid.
	// A boundary touch with no traversed foreign span is not an exit.
	bool FirstExit( const double start[ 3 ], const double end[ 3 ], int owner, const bspSettings_t &limits,
					uint64_t &remainingWork, procAreaExit_t &out, procAreaDiagnostic_t &diagnostic,
					bool stopAtSolid = false ) const;
	// Corner order is near/far, then Y, then X. The near cap can collapse to
	// the projector apex. Returns false on incomplete or invalid queries.
	// A successful negative result includes a point in a rejected leaf.
	// Optional masks have AreaCount entries. The default permits only the owner.
	bool ContainsFrustum( const double corners[ 8 ][ 3 ], int owner, const bspSettings_t &limits,
						  uint64_t &remainingWork, procAreaContainment_t &out, procAreaDiagnostic_t &diagnostic,
						  bool allowSolid = false, const bool *allowedAreas = NULL, bool *visitedAreas = NULL ) const;

	int AreaCount( ) const {
		return areaCount;
	}

	int NodeCount( ) const {
		return nodes.Num( );
	}

	uint64_t StorageBytes( ) const {
		return uint64_t( nodes.NumAllocated( ) ) * sizeof( procAreaNode_t );
	}

private:
	idList<procAreaNode_t> nodes;
	int					   areaCount = 0;
	int					   treeDepth = 0;
};

// Input must be a native dmap text PROC. Compare its stored CRC with the
// independently parsed matching native map's GetGeometryCRC().
// Optional bounds are indexed by area. Empty models have hasVertices == false.
// These are raw vertex bounds, before material-dependent runtime deformation.
bool ReadProcAreas( idFile &file, uint32_t expectedMapCRC, const bspSettings_t &limits, procAreaView_t &out,
					procAreaDiagnostic_t &diagnostic, idList<procAreaBounds_t> *bounds = NULL );

// If clip is NULL, report the first hull's volume. Otherwise report exact
// intersection volume, with zero for contact without interior overlap.
bool ConvexFrustumVolume( const double corners[ 8 ][ 3 ], const double ( *clip )[ 3 ], const bspSettings_t &limits,
						  uint64_t &work, double &volume );

} // namespace q3converter
#endif
