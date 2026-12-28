// Copyright (C) 2026 JKX
#pragma once

#include "BoltPolicy.h"
#include "../ai/Capture.h"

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

// Raven gathers the box before breaking brushes or damaging victims. Script
// callbacks can remove actors, so resolve each candidate again by spawn ID.
inline int BeastCandidatesJK3( idActor &actor, const idVec3 &point, float radius,
							   idEntityPtr<idEntity> ( &targets )[ MAX_BOLT_ENTITIES ] ) {
	idEntity *nearby[ MAX_BOLT_ENTITIES ];
	const int count = GetEntsNearBolt( actor, point, radius, nearby );
	for ( int i = 0; i < count; ++i ) {
		targets[ i ] = nearby[ i ];
	}
	return count;
}

inline beastRange_t BeastContactRangeJK3( const idActor &target, float distanceSq, float radius, bool rancor,
										  bool smash, bool bite ) {
	const beastRange_t range = BeastRangeJK3( distanceSq, radius, smash );
	if ( !rancor || range == beastRange_t::Miss ) {
		return range;
	}
	const idActor *holder = CapturingMonsterJK3( target );
	boltHolder_t   kind	  = boltHolder_t::None;
	if ( holder ) {
		const char *name = holder->spawnArgs.GetString( "npc_class" );
		kind			 = !idStr::Icmp( name, "rancor" )  ? boltHolder_t::Rancor
						   : !idStr::Icmp( name, "wampa" ) ? boltHolder_t::Wampa
														   : boltHolder_t::Other;
	}
	return RancorVictimJK3( gameLocal.isMultiplayer, !smash && !bite, target.IsHidden( ), kind ) ? range
																								 : beastRange_t::Miss;
}

} // namespace jkx
