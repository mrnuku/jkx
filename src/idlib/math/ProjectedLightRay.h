// Copyright (C) 2026 JKX
// CPU ray through a converter-authored projector plane in source-space axes.
#pragma once

inline void ProjectedLightRay( const float target[ 3 ], const float right[ 3 ], const float up[ 3 ], double targetDepth,
							   double horizontal, double vertical, double ray[ 3 ] ) {
	const double u = horizontal / targetDepth;
	const double v = vertical / targetDepth;
	for ( int axis = 0; axis < 3; ++axis ) {
		ray[ axis ] = target[ axis ] / targetDepth + u * right[ axis ] + v * up[ axis ];
	}
}
