// Copyright (C) 2026 JKX
#pragma once

#include "JediTactics.h"
#include "../weapon/SaberSweep.h"

namespace jkx {

inline bool JediIncomingSwing( idAI &defender, idEntity &attacker, const idVec3 &base, const idVec3 &tip,
							   const idVec3 &baseDelta, const idVec3 &tipDelta, idVec3 &incoming, idVec3 &motion,
							   float &distance ) {
	const idBounds &bounds = defender.GetPhysics( )->GetAbsBounds( );
	idVec3			bottom = defender.GetPhysics( )->GetOrigin( );
	bottom.z			   = bounds[ 0 ].z;
	idVec3 top			   = bottom;
	top.z				   = bounds[ 1 ].z;
	idVec3		point;
	idVec3		axis;
	const float fraction = jkx::SaberClosestPoints( base, tip, bottom, top, point, axis );
	idVec3		toward	 = axis - point;
	distance			 = toward.Normalize( );
	if ( distance > defender.GetPhysics( )->GetBounds( )[ 1 ].x * 5.0f ) {
		return false;
	}
	// Jedi_SaberBlock weights base motion by the contact's distance from the hilt.
	motion			   = baseDelta * fraction + tipDelta * ( 1.0f - fraction );
	const idVec3   end = point + motion * 200.0f;
	trace_t		   tr;
	const idBounds bladeWidth( idVec3( -4, -4, -4 ), idVec3( 4, 4, 4 ) );
	gameLocal.TraceBounds( &defender, tr, point, end, bladeWidth, CONTENTS_BODY, &attacker );
	if ( tr.fraction > 0.0f && tr.fraction < 1.0f ) {
		incoming = tr.endpos;
	} else {
		// Outcast compares displacement along the body axis direction, in units per sample.
		if ( !jk2::JediSwingApproaches( motion * toward ) ) {
			return false;
		}
		jkx::SaberClosestPoints( point, end, bottom, top, axis, incoming );
	}
	return true;
}

} // namespace jkx
