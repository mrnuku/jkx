#pragma once
#include "SaberBodyTrace.h"

namespace jkx {

inline int TraceSaberBody( idEntity &entity, const idVec3 &start, const idVec3 &end, saberBodyInterval_t *out,
						   int capacity, bool *openSkin = NULL ) {
	const renderEntity_t *render	= entity.GetRenderEntity( );
	idVec3				  direction = end - start;
	const float			  length	= direction.Normalize( );
	if ( length <= 0.001f || render == NULL || entity.GetModelDefHandle( ) < 0 ) {
		return 0;
	}
	float low;
	float high;
	render->bounds.AxisProjection( render->origin - start, render->axis, direction, low, high );
	if ( low >= length || high <= 0.0f ) {
		return 0;
	}
	return SaberBodyIntervals(
		low - 1.0f, high + 1.0f, length,
		[ & ]( float from, float to, float &distance, int &joint, const char *&surface, idVec3 &normal ) {
			modelTrace_t hit;
			if ( !gameRenderWorld->ModelTrace( hit, entity.GetModelDefHandle( ), start + direction * from,
											   start + direction * to, 0.0f ) ) {
				return false;
			}
			distance = from + ( to - from ) * hit.fraction;
			joint	 = hit.jointNumber;
			surface	 = hit.surfaceName;
			normal	 = hit.normal;
			return true;
		},
		out, capacity, openSkin );
}

} // namespace jkx
