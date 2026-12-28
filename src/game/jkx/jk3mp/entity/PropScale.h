// Copyright (C) 2026 JKX
#pragma once

#include "../ai/ActorState.h"

namespace jkx {

// CG_Mover scales its second model only. Q3Rotor already incorporated
// model2scale in the imported mesh, independently of later ICARUS writes.
constexpr float PropScaleJK3MP( int percent, bool mover, bool secondary, float bakedPercent ) {
	if ( mover && !secondary ) {
		return 1.0f;
	}
	if ( !secondary || !( bakedPercent >= 1 ) ) {
		return ModelScaleFactorJK3MP( percent, 1.0f );
	}
	// Divide percentages directly to avoid rebuilding an identical mesh
	// when dividing the baked scale by 100 and multiplying back rounds.
	const int baked	 = bakedPercent >= 1023 ? 1023 : int( bakedPercent );
	const int packed = ModelScaleBitsJK3MP( percent );
	return float( packed ? packed : 100 ) / baked;
}

// FinishSurfaces appends one reversed copy per two-sided lit material.
// The existing front and back therefore both contribute to the count.
constexpr int PropSourceSurfacesJK3MP( int total, int twoSided ) {
	return twoSided < 0 || twoSided > total || ( twoSided & 1 ) ? 0 : total - twoSided / 2;
}

} // namespace jkx
