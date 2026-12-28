// Copyright (C) 2026 JKX
#pragma once

#include "BoltPolicy.h"

namespace jkx {

// A Ghoul2 tag can have multiple influences. Use the same converted
// offsets and weights for hit classification and moving contact points.
inline bool HitMarkerPosition( idActor &actor, const char *name, idVec3 &center ) {
	const idRenderModel *model = actor.GetAnimator( )->ModelHandle( );
	const idDict *markers = model ? gameLocal.FindEntityDefDict( va( "hitMarkers/%s", model->Name( ) ), false ) : NULL;
	const int	  count	  = markers ? markers->GetInt( name ) : 0;
	if ( !ValidBoltWeights( count ) ) {
		return false;
	}
	center = vec3_origin;
	for ( int i = 0; i < count; ++i ) {
		const char		   *bone  = markers->GetString( va( "%s_joint%d", name, i ) );
		const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( bone );
		idVec3				origin;
		idMat3				axis;
		if ( joint == INVALID_JOINT || !actor.GetJointWorldTransform( joint, gameLocal.time, origin, axis ) ) {
			return false;
		}
		const idVec3 offset = markers->GetVector( va( "%s_offset%d", name, i ) );
		center += ( origin + offset * axis ) * markers->GetFloat( va( "%s_weight%d", name, i ) );
	}
	return true;
}

inline bool GetBoltPosition( idActor &actor, const char *marker, const char *bone, idVec3 &point ) {
	if ( marker && HitMarkerPosition( actor, marker, point ) ) {
		return true;
	}
	const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( bone );
	idMat3				axis;
	return joint != INVALID_JOINT && actor.GetJointWorldTransform( joint, gameLocal.time, point, axis );
}

// The box query is deliberately broader than the caller's final sphere.
inline int GetEntsNearBolt( idActor &actor, const idVec3 &point, float radius,
							idEntity *( &nearby )[ MAX_BOLT_ENTITIES ] ) {
	return gameLocal.EntitiesTouchingBounds( &actor, idBounds( point ).Expand( radius ), MASK_ALL, nearby,
											 MAX_BOLT_ENTITIES );
}

} // namespace jkx
