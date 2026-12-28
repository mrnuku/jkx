// Copyright (C) 2026 JKX
#pragma once

#include "LightningPolicy.h"

namespace jkx {

inline void HugeLightningJK3( idEntity &owner, const idVec3 &start, int source ) {
	// env/huge_lightning uses org2fromTrace, independent of any damage
	// contact. FxScheduler ignores actors and uses a mode-specific reach.
	const bool	 mp = gameLocal.isMultiplayer;
	const idVec3 to( start.x, start.y, LightningTraceEndJK3( start.z, mp ) );
	trace_t		 trace = { };
	gameLocal.TracePoint( &owner, trace, start, to, mp ? MASK_SOLID : CONTENTS_SOLID | CONTENTS_PROJECTILECLIP, NULL );
	const idVec3 end  = !mp && trace.fraction == 0 ? start : trace.endpos;
	const idMat3 axis = trace.fraction < 1.0f && trace.c.normal != vec3_zero ? trace.c.normal.ToMat3( ) : mat3_identity;
	const idMat3 down = idVec3( 0, 0, -1 ).ToMat3( );
	// traceImpactFx runs even for the full-length trace. The effect's
	// own one-or-two count is presentation-only, outside the storm rolls.
	idRandom  visual( gameLocal.time ^ source );
	const int count = LightningBoltCountJK3( visual.RandomFloat( ) );
	for ( int i = 0; i < count; ++i ) {
		gameLocal.PlayEffect( owner.spawnArgs, mp ? "fx_impact" : "fx_lightning_impact", end, axis, false, vec3_origin,
							  mp );
		gameLocal.PlayEffect( owner.spawnArgs, mp ? "fx_strike" : "fx_huge_lightning", start, down, false, end, mp );
	}
}

}
