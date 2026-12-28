// Copyright (C) 2026 JKX
#pragma once

#include "Perception.h"

namespace jkx {

// G_ClearLOS retraces from the obstruction, ignoring only that pane.
// Native actor hulls can end the trace at the intended target itself.
inline bool ClearSightSegmentSP( const idEntity &observer, const idVec3 &eyes, const idVec3 &point,
								 const idEntity &target ) {
	const idEntity *ignore = &observer;
	idVec3			start  = eyes;
	for ( int panes = 0;; ++panes ) {
		trace_t trace;
		gameLocal.TracePoint( &observer, trace, start, point, MASK_OPAQUE, ignore );
		if ( trace.fraction == 1.0f ) {
			return true;
		}
		ignore = gameLocal.GetTraceEntity( trace );
		if ( ignore == &target ) {
			return true;
		}
		if ( !RetraceSightSP( panes, ignore && ignore->spawnArgs.GetBool( "breakable_glass" ) ) ) {
			return false;
		}
		start = trace.endpos;
	}
}

} // namespace jkx
