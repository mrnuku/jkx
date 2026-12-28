// Copyright (C) 2026 JKX
#pragma once
#include "SaberBodyTrace.h"

namespace jkx {

inline int TraceSaberBody( idEntity &entity, const idVec3 &start, const idVec3 &end, saberBodyInterval_t *out,
						   int capacity, bool *openSkin = NULL, float radius = 0.0f ) {
	const renderEntity_t *render	= entity.GetRenderEntity( );
	idVec3				  direction = end - start;
	const float			  length	= direction.Normalize( );
	if ( length <= 0.001f || render == NULL || entity.GetModelDefHandle( ) < 0 ) {
		return 0;
	}
	if ( radius > 0.0f ) {
		// Ghoul2 radius contacts all carry G2_FRONTFACE. WP_SaberDamageEffects
		// measures the first to last contact, or the remaining ray for a lone entry.
		if ( capacity <= 0 || !render->bounds.Expand( radius ).LineIntersection(
								  ( start - render->origin ) * render->axis.Transpose( ),
								  ( end - render->origin ) * render->axis.Transpose( ) ) ) {
			return 0;
		}
		float first = length;
		float last	= 0.0f;
		int	  count = 0;
		for ( int sign = 1; sign >= -1; sign -= 2 ) {
			float		cursor = sign > 0 ? 0.0f : length;
			const float limit  = sign > 0 ? length : 0.0f;
			for ( int i = 0; i < 16 && ( limit - cursor ) * sign > 0.0f; ++i ) {
				modelTrace_t hit;
				if ( !gameRenderWorld->ModelTrace( hit, entity.GetModelDefHandle( ), start + direction * cursor,
												   start + direction * limit, radius ) ) {
					break;
				}
				const float distance = cursor + ( limit - cursor ) * hit.fraction;
				if ( count == 0 || distance < first ) {
					first	 = distance;
					out[ 0 ] = { first, length, hit.jointNumber, hit.surfaceName, first, hit.normal };
				}
				last = Max( last, distance );
				++count;
				cursor = distance + sign * 0.001f;
			}
		}
		if ( count > 1 ) {
			out[ 0 ].exit = last;
		}
		return count > 0 ? 1 : 0;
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
