#ifndef __Q3_CONVERTER_BESPIN_GROUPS_H__
#define __Q3_CONVERTER_BESPIN_GROUPS_H__

#include "Q3LightLayout.h"
#include "Q3Geometry.h"

namespace q3converter {
bool BuildBespinBrushVisibility( const bspView_t &bsp, const retainedLightSet_t &retained, float distance,
								 const bspSettings_t &limits, uint64_t &remainingWork, idList<bool> &visibility );

// A supplied visibility mask is row-major in retained source order. Both
// directions must be visible. Null means no occlusion test was performed.
bool BuildBespinLightGroups( const retainedLightSet_t &retained, float distance, const bool *pairVisible,
							 int pairVisibleCount, const bspSettings_t &limits, uint64_t &remainingWork,
							 bespinLightLayout_t &layout, bespinLayoutDiagnostic_t &diagnostic );
}

#endif
