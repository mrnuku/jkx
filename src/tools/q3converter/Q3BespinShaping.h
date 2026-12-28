// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_BESPIN_SHAPING_H__
#define __Q3_CONVERTER_BESPIN_SHAPING_H__

#include "Q3BespinRanking.h"

namespace q3converter {
struct bespinShapingReport_t {
	int	   shaped				 = 0;
	double originalContribution	 = 0;
	double selectedContribution	 = 0;
	double predictedContribution = 0;
};

// Fit chosen lights to the strongest receiver samples, padded by 16 units.
// Receiver weights and emitters stay fixed. Only origins and XYZ radii change.
bool ShapeBespinDirectLights( const idList<bespinReceiver_t> &receivers, const bespinLightScores_t &scores,
							  float coverage, const bspSettings_t &limits, uint64_t &remainingWork,
							  bespinLightLayout_t &layout, bespinShapingReport_t &report,
							  bespinLayoutDiagnostic_t &diagnostic );
}

#endif
