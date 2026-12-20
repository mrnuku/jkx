#pragma once

#include "HullClearance.h"
#include "../entity/OriginMarker.inl"

namespace jkx {
// G_CheckInSolid sweeps only the portion above the source origin. The
// converted actor's origin is at its feet, so its trace end is already
// the adjusted placement. The second pass may report failure but must
// never adjust the point a second time.
inline bool CheckInSolid( idEntity &self, idVec3 &feet, float drop, idBounds hull, int mask, bool fix ) {
	if ( !mask || drop <= 0.0f || hull[ 1 ].z <= drop ) {
		return false;
	}
	hull[ 0 ].z = 0.0f;
	hull[ 1 ].z -= drop;
	for ( ;; ) {
		idVec3 origin = feet;
		origin.z += drop;
		trace_t trace;
		const bool startSolid = gameLocal.TraceBounds( &self, trace, origin, origin, hull, mask, &self );
		if ( !startSolid ) {
			gameLocal.TraceBounds( &self, trace, origin, feet, hull, mask, &self );
		}
		const hullClearance_t result = HullClearance( startSolid, trace.fraction, fix );
		if ( result != hullClearance_t::Raise ) {
			return result == hullClearance_t::Blocked;
		}
		feet = trace.endpos;
		fix = false;
	}
}

inline void SpawnNavigationMarker( idEntity &marker ) {
	if ( ExpireOriginMarker( marker ) ) {
		return;
	}
	const int width = marker.spawnArgs.GetInt( "navgoal_half_width" );
	const bool combat = marker.spawnArgs.GetBool( "combat_point" );
	if ( !NavigationMarker( GameVariant( marker.GetGameTitle( ), gameLocal.isMultiplayer ), width, combat ) ) {
		return;
	}
	idVec3 origin = marker.GetPhysics( )->GetOrigin( );
	// SP_waypoint_navgoal checks currentOrigin without fixing it and stores
	// the raised tag separately. Like Raven's unlinked tags, static markers
	// have a zero clip mask. Never substitute the actor's movement mask.
	if ( !combat && !marker.spawnArgs.GetBool( "navgoal_solid_ok" ) ) {
		const float half = float( width );
		const idBounds hull( idVec3( -half, -half, 0 ), idVec3( half, half, 56 ) );
		idVec3 feet = origin;
		feet.z -= 24.0f;
		if ( CheckInSolid( marker, feet, 24.0f, hull, marker.GetPhysics( )->GetClipMask( ), false ) ) {
			gameLocal.Warning( "Waypoint_navgoal %s at %s in solid", marker.GetName( ), origin.ToString( ) );
		}
	}
	origin.z = NavigationTagHeight( origin.z );
	marker.SetOrigin( origin );
}

inline bool ExpandPointToBBox( idEntity &self, idVec3 &point, const idBounds &bounds, int mask ) {
	idVec3 start = point;
	for ( int i = 0; i < 3; i++ ) {
		if ( gameLocal.Contents( &self, start, NULL, mat3_identity, mask, &self ) ) {
			return false;
		}
		idVec3 end = start;
		end[ i ] += bounds[ 0 ][ i ];
		trace_t trace;
		if ( gameLocal.TracePoint( &self, trace, start, end, mask, &self ) ) {
			end = start;
			end[ i ] += ExpandDistance( bounds[ 0 ][ i ], bounds[ 1 ][ i ], trace.fraction );
			if ( gameLocal.TracePoint( &self, trace, start, end, mask, &self ) ) {
				return false;
			}
			start = end;
		}
	}
	// The axis probes can miss a solid corner. Commit only after testing
	// the entire translated box, leaving the alert position intact on failure.
	trace_t trace;
	if ( gameLocal.TraceBounds( &self, trace, start, start, bounds, mask, &self ) ) {
		return false;
	}
	point = start;
	return true;
}
} // namespace jkx
