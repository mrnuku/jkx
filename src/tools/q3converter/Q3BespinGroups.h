// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_BESPIN_GROUPS_H__
#define __Q3_CONVERTER_BESPIN_GROUPS_H__

#include "Q3LightLayout.h"
#include "Q3Geometry.h"

namespace q3converter {
class worldTriangleTrace_t;

bool BuildBespinPairVisibility( const bspView_t &bsp, const retainedLightSet_t &retained, float distance,
								const worldTriangleTrace_t &triangles, const bspSettings_t &limits,
								uint64_t &remainingWork, idList<bool> &visibility );

// A supplied visibility mask is row-major in retained source order. Both
// directions must be visible. Null means no occlusion test was performed.
bool BuildBespinLightGroups( const retainedLightSet_t &retained, float distance, const bool *pairVisible,
							 int pairVisibleCount, const bspSettings_t &limits, uint64_t &remainingWork,
							 bespinLightLayout_t &layout, bespinLayoutDiagnostic_t &diagnostic );
}

#endif
