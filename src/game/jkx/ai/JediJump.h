// Copyright (C) 2026 JKX
#pragma once

#include "JediJumpPolicy.h"
#include "../common/movement/TrajectoryGravity.h"

namespace jkx {

// Jedi_CheckJumps checks an ordinary or charged combat jump. A deliberate
// jump to a navigation goal has its own trajectory selection and landing rules.
inline bool JediJumpSafe( idAI &actor, const idVec3 &launch, const char *&reason ) {
	if ( actor.spawnArgs.GetBool( "no_acrobatics" ) ) {
		reason = "no_acrobatics";
		return false;
	}
	// Raven assumes a vertical jump is safe because air steering is suppressed.
	if ( launch.x == 0.0f && launch.y == 0.0f ) {
		reason = "vertical";
		return true;
	}
	const idPhysics *physics   = actor.GetPhysics( );
	const idVec3	 origin	   = physics->GetOrigin( );
	const idBounds	&hull	   = physics->GetBounds( );
	const int		 solidMask = physics->GetClipMask( ) & ~CONTENTS_AAS_SOLID;
	const float		 gravity   = gameLocal.isMultiplayer ? objectGravityMP : g_gravity.GetFloat( );
	idVec3			 previous  = origin;
	trace_t			 trace;
	for ( int ms = 500; ms <= 4000; ms += 500 ) {
		const float	 t	   = MS2SEC( ms );
		const idVec3 point = origin + launch * t - idVec3( 0, 0, 0.5f * gravity * t * t );
		// The importer maps BOTCLIP to aassolid. Keep monsterclip in
		// the ordinary hull mask even when descending through bot clips.
		const int mask = JediJumpSegmentMask( solidMask, CONTENTS_AAS_SOLID, previous.z, point.z );
		if ( jk2::TraceMovementHull( actor, trace, previous, point, hull, mask ) ) {
			reason = "start_solid";
			return false;
		}
		if ( trace.fraction < 1.0f ) {
			if ( trace.c.contents & CONTENTS_AAS_SOLID ) {
				reason = "botclip";
				return false;
			}
			break;
		}
		previous = point;
	}
	// Probe below the first obstruction. A wall may have a safe floor beneath
	// it. An overlapping floor counts as support, but breakable glass never does.
	const idVec3 start	= trace.endpos;
	idVec3		 bottom = start;
	if ( !JediJumpFloorProbe( origin.z, start.z, bottom.z ) ) {
		reason = "drop";
		return false;
	}
	const bool		startSolid = jk2::TraceMovementHull( actor, trace, start, bottom, hull, solidMask );
	const idEntity *support	   = startSolid || trace.fraction < 1.0f ? gameLocal.GetTraceEntity( trace ) : NULL;
	const bool		glass	   = support && support->spawnArgs.GetBool( "breakable_glass" );
	if ( !JediJumpSupported( startSolid, trace.fraction, glass ) ) {
		reason = glass ? "breakable_glass" : "no_landing";
		return false;
	}
	reason = "landing";
	return true;
}

} // namespace jkx
