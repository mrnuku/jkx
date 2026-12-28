// Copyright (C) 2026 JKX
#pragma once

namespace jk2 {
inline idVec3 ShieldContactPoint( idActor &actor, const idPhysics &physics, idEntity *inflictor,
								  const idDict &damageDef, const idVec3 *contact, int location, const idVec3 &dir ) {
	idVec3 point;
	idMat3 jointAxis;
	if ( contact != NULL ) {
		point = *contact;
	} else if ( inflictor && inflictor->IsType( idProjectile::Type ) && damageDef.GetFloat( "radius" ) == 0.0f ) {
		// Direct projectiles move to their collision endpoint before dealing damage.
		point = inflictor->GetPhysics( )->GetOrigin( );
	} else if ( location < 0 || location >= actor.GetAnimator( )->NumJoints( ) ||
				!actor.GetJointWorldTransform( static_cast<jointHandle_t>( location ), gameLocal.time, point,
											   jointAxis ) ) {
		const idBounds &bounds = physics.GetAbsBounds( );
		point				   = bounds.GetCenter( );
		idVec3 incoming		   = dir;
		if ( incoming.Normalize( ) > 0.0f ) {
			const idVec3 outside = point - incoming * ( ( bounds[ 1 ] - bounds[ 0 ] ).Length( ) + 1.0f );
			float		 distance;
			if ( bounds.RayIntersection( outside, incoming, distance ) ) {
				point = outside + incoming * distance;
			}
		}
	}
	return point;
}
} // namespace jk2
