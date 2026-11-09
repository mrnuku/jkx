// Bounded ownership queries for the native dmap PROC area tree.
#ifndef __Q3_CONVERTER_PROC_H__
#define __Q3_CONVERTER_PROC_H__

#include "Q3Bsp.h"

class idFile;

namespace q3converter {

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
	PROC_AREA_CANCELLED
};

struct procAreaDiagnostic_t {
	procAreaError_t error	   = PROC_AREA_OK;
	int				sourceNode = -1;
	int				depth	   = 0;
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

	int AreaCount( ) const {
		return areaCount;
	}

	int NodeCount( ) const {
		return nodes.Num( );
	}

private:
	idList<procAreaNode_t> nodes;
	int					   areaCount = 0;
};

// Input must be a native dmap text PROC. Compare its stored CRC with the
// independently parsed matching native map's GetGeometryCRC().
bool ReadProcAreas( idFile &file, uint32_t expectedMapCRC, const bspSettings_t &limits, procAreaView_t &out,
					procAreaDiagnostic_t &diagnostic );

} // namespace q3converter
#endif
