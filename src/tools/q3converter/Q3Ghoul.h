// Copyright (C) 2026 JKX
#pragma once

#include "Q3Entities.h"

namespace q3converter {
// OpenJK added placement and scale to both SP_misc_model_ghoul paths.
// The vector takes priority, and zero on the scalar key means unscaled.
inline bool GhoulScale( const entityView_t &entities, int i, float scale[ 3 ] ) {
	bool found;
	if ( !entities.Vector( i, "modelscale_vec", scale, found ) ) {
		return false;
	}
	if ( !found ) {
		float uniform = 0.0f;
		if ( !entities.Scalar( i, "modelscale", uniform, found ) ) {
			return false;
		}
		for ( int axis = 0; axis < 3; ++axis ) {
			scale[ axis ] = uniform != 0.0f ? uniform : 1.0f;
		}
	}
	return true;
}
} // namespace q3converter
