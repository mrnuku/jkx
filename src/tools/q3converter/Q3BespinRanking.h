// Copyright (C) 2026 JKX
#ifndef __Q3_CONVERTER_BESPIN_RANKING_H__
#define __Q3_CONVERTER_BESPIN_RANKING_H__

#include "Q3BespinReceivers.h"
#include "Q3LightLayout.h"

namespace q3converter {
typedef bool ( *bespinReceiverVisibility_t )( void *context, const bespinReceiver_t &receiver, const float emitter[ 3 ],
											  uint64_t &remainingWork, bool &visible );

struct bespinLightScores_t {
	idList<float> reference;
	idList<float> contributions; // row-major, using the unchanged layout row order
};

// Returns a geometric approximation of the square point-light material.
float BespinReceiverContribution( const bespinLayoutLight_t &light, const bespinReceiver_t &receiver );

// Updates direct/key/shadow flags on success. Existing key lights remain protected.
// The caller accounts for already-live source, layout and receiver memory.
bool RankBespinDirectLights( const retainedLightSet_t &retained, const idList<bespinReceiver_t> &receivers,
							 const bespinLightRecipe_t &recipe, bespinReceiverVisibility_t visibility, void *context,
							 const bspSettings_t &limits, uint64_t &remainingWork, bespinLightLayout_t &layout,
							 bespinLightScores_t &scores, bespinLayoutDiagnostic_t &diagnostic );
}

#endif
