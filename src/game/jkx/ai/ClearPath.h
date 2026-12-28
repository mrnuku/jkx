// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Jedi_ClearPathToSpot checks both clearance and floor support along the segment.
inline bool ClearPathToSpot( idAI &actor, const idEntity *target, const idVec3 &dest, bool debug = false ) {
	const idVec3 start = actor.GetPhysics( )->GetOrigin( );
	idBounds	 hull  = actor.GetPhysics( )->GetBounds( );
	const float	 step  = 18.0f;
	// Raven Jedi_ClearPathToSpot lifts the hull over steps, then checks
	// support at body-width intervals. The destination itself is assumed safe.
	hull[ 0 ].z += step;
	const int mask = actor.GetPhysics( )->GetClipMask( );
	trace_t	  trace;
	if ( jk2::TraceMovementHull( actor, trace, start, dest, hull, mask ) ) {
		if ( debug ) {
			const idEntity *hit = gameLocal.GetTraceEntity( trace );
			gameLocal.Printf( "JEDI_DIRECT_PATH t=%d actor=%s result=startsolid hit=%s\n", gameLocal.time,
							  actor.GetName( ), hit ? hit->GetName( ) : "world" );
		}
		return false;
	}
	if ( trace.fraction < 1.0f ) {
		return target && gameLocal.GetTraceEntity( trace ) == target;
	}
	idVec3		direction = dest - start;
	const float distance  = direction.Normalize( );
	const float stride	  = Max( 1.0f, hull[ 1 ].x - hull[ 0 ].x );
	const float drop	  = dest.z > start.z ? step : 64.0f;
	for ( float offset = stride; offset < distance; offset += stride ) {
		const idVec3 sample = start + direction * offset;
		const idVec3 bottom = sample - idVec3( 0, 0, drop );
		if ( !gameLocal.TraceBounds( &actor, trace, sample, bottom, hull, mask, &actor ) &&
			 !gameLocal.TraceBounds( &actor, trace, sample, sample, hull, mask, &actor ) ) {
			return false;
		}
	}
	return true;
}
}
