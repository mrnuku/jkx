// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_BESPIN_RECEIVERS_H__
#define __Q3_CONVERTER_BESPIN_RECEIVERS_H__

#include "Q3Geometry.h"

namespace q3converter {
struct bespinReceiver_t {
	float position[ 3 ];
	float normal[ 3 ];
	int	  sourceSurface;
};

// Optional eligibility is indexed by original BSP surface, including inline models.
// Samples only model 0, with equal contribution weight per sample.
// Limits include the source BSP bytes. The caller accounts for any other live data.
bool SampleBespinReceivers( const bspView_t &bsp, const bool *receiveSurfaces, int receiveSurfaceCount, int sampleCount,
							const geometrySettings_t &settings, uint64_t &remainingWork,
							idList<bespinReceiver_t> &receivers, geometryDiagnostic_t &diagnostic );
}

#endif
