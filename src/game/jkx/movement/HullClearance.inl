// Copyright (C) 2026 JKX
#include "../ai/Waypoints.h"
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

void SpawnWaypoint( idEntity &marker, gameVariant_t variant, bool smallPoint );

inline bool NavigationNodeClearJK3( idEntity &marker, const idVec3 &origin ) {
	// NAV::SpawnedPoint probes the medium hull even on small points and
	// SOLID_OK nodes. MoveTrace ignores player zero and never retries this
	// probe without BOTCLIP (converted to aassolid).
	const idBounds medium( idVec3( -20, -20, 0 ), idVec3( 20, 20, 60 ) );
	constexpr int  mask = MASK_MONSTERSOLID | CONTENTS_AAS_SOLID;
	trace_t		   hit;
	if ( gameLocal.TraceBounds( &marker, hit, origin, origin, medium, mask, gameLocal.entities[ 0 ] ) ||
		 gameLocal.TraceBounds( &marker, hit, origin, origin + idVec3( 0, 0, 5 ), medium, mask,
								gameLocal.entities[ 0 ] ) ) {
		gameLocal.Warning( "Nav point %s at %s in solid", marker.GetName( ), origin.ToString( ) );
		return false;
	}
	return true;
}

inline void SpawnNavigationMarker( idEntity &marker ) {
	if ( ExpireOriginMarker( marker ) ) {
		return;
	}
	const gameVariant_t variant = GameVariant( marker.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant == gameVariant_t::NONE || variant == gameVariant_t::JK2MP ) {
		return;
	}
	const char *type	   = marker.spawnArgs.GetString( "source_class" );
	const bool	smallPoint = !idStr::Icmp( type, "waypoint_small" );
	if ( variant == gameVariant_t::JK3SP &&
		 ( smallPoint || !idStr::Icmp( type, "waypoint" ) || marker.spawnArgs.GetBool( "combat_point" ) ||
		   marker.spawnArgs.GetInt( "navgoal_half_width" ) == 16 ) ) {
		ClearWaypointsJK3( );
	}
	if ( smallPoint || !idStr::Icmp( type, "waypoint" ) ) {
		SpawnWaypoint( marker, variant, smallPoint );
		return;
	}
	const int width = marker.spawnArgs.GetInt( "navgoal_half_width" );
	const bool combat = marker.spawnArgs.GetBool( "combat_point" );
	if ( !NavigationMarker( variant, width, combat ) ) {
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
	if ( !combat ) {
		// TAG_Add stores angles for explicit script lookup. Reaching the
		// marker by itself does not make an actor turn towards this heading.
		if ( marker.spawnArgs.FindKey( "source_angles" ) ) {
			marker.SetAngles( marker.spawnArgs.GetAngles( "source_angles" ) );
		}
		const float radius	 = marker.spawnArgs.GetFloat( "navgoal_radius" );
		const int	distance = NavigationGoalRadius( width, radius );
		marker.spawnArgs.SetInt( "navgoal_tag_radius", distance );
		marker.spawnArgs.SetBool( "navgoal_use_radius",
								  variant == gameVariant_t::JK3SP || ( width == 16 && radius != 0.0f ) );
	}
	if ( variant == gameVariant_t::JK3SP ) {
		idVec3 node = origin;
		node.z		= NavigationNodeHeightJK3( origin.z, combat );
		// The separate combat point or script tag has already been
		// registered in Raven's spawner when graph admission fails.
		marker.spawnArgs.SetBool( "waypoint_blocked", !NavigationNodeClearJK3( marker, node ) );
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

// NPC_ST_InvestigateEvent expands from Raven's waist. A nearby actor does
// not obstruct the search, but authored BOTCLIP (native AAS solid) does.
inline investigationHull_t InvestigationHull( idEntity &self, idVec3 &center, idVec3 &feet ) {
	const idPhysics &physics = *self.GetPhysics( );
	const idVec3	 offset	 = -physics.GetGravityNormal( ) * 24.0f;
	const idBounds	 bounds	 = physics.GetBounds( ).Rotate( physics.GetAxis( ) ).Translate( -offset );
	const int		 mask	 = InvestigationMask( physics.GetClipMask( ), CONTENTS_BODY, CONTENTS_AAS_SOLID );
	if ( !ExpandPointToBBox( self, center, bounds, mask ) ) {
		return investigationHull_t::Blocked;
	}
	// A clear box over a drop deeper than 512 does not try a combat point.
	trace_t floor;
	gameLocal.TraceBounds( &self, floor, center, center + physics.GetGravityNormal( ) * 512.0f, bounds, mask, &self );
	feet = floor.endpos - offset;
	if ( floor.fraction >= 1.0f ) {
		return investigationHull_t::TooHigh;
	}
	center = floor.endpos;
	return investigationHull_t::Reachable;
}
} // namespace jkx
