// Copyright (C) 2026 JKX
// CPU-only v8 export primitives for imported Raven ambient light.
#ifndef __Q3_CONVERTER_SOURCE_GRID_WRITE_H__
#define __Q3_CONVERTER_SOURCE_GRID_WRITE_H__

#include "Q3Proc.h"
#include "Q3SourceGrid.h"

namespace q3converter {

struct sourceGridAreaPlan_t {
	float origin[ 3 ];
	float spacing[ 3 ];
	int	  dimensions[ 3 ];
	int	  probeCount;
};

struct sourceGridAreaStats_t {
	int valid	   = 0;
	int validBlack = 0;
};

// The input bounds must be the renderer's actual compiled world-model bounds.
bool PlanSourceAmbientGrid( const idList<procAreaBounds_t> &bounds, const sourceGridLayout_t &source, int totalBudget,
							const bspSettings_t &limits, idList<sourceGridAreaPlan_t> &plans );

// Each stream is caller-owned and unpublished. Start metadata with "LGRID 8\n".
// Sync and publish atlases first, then metadata. No live light state is changed.
bool WriteSourceAmbientArea( const sourceGridView_t &source, const procAreaView_t &ownership, int area,
							 const sourceGridAreaPlan_t &plan, const bspSettings_t &limits, uint64_t &remainingWork,
							 idFile &metadata, idFile &ambient, idFile &visibility, idFile &position,
							 sourceGridAreaStats_t &stats );

} // namespace q3converter
#endif
