// Copyright (C) 2026 JKX
#pragma once

#include "JediPredictionPolicy.h"

namespace jkx {

struct jediEnemyInfo_t {
	idVec3 destination;
	idVec3 direction;
	idVec3 moveDirection;
	float  distance;
	float  speed;
};

inline jediEnemyInfo_t JediEnemyInfo( const idActor &observer, const idEntity &target, float bladeLength ) {
	const idPhysics *self  = observer.GetPhysics( );
	const idPhysics *other = target.GetPhysics( );
	const bool		 actor = target.IsType( idActor::Type );
	jediEnemyInfo_t	 info;
	info.destination   = other->GetOrigin( );
	info.moveDirection = actor ? other->GetLinearVelocity( ) : vec3_zero;
	info.speed		   = info.moveDirection.Normalize( );
	if ( actor ) {
		info.destination += info.moveDirection * JediEnemyLead( info.speed );
	} else {
		// In Q4 feet coordinates the original +24 player-origin adjustment cancels out.
		info.destination.z += other->GetBounds( )[ 0 ].z - self->GetBounds( )[ 0 ].z;
	}
	info.direction = info.destination - self->GetOrigin( );
	info.distance  = JediEnemyRange( info.direction.Normalize( ), actor, bladeLength, self->GetBounds( )[ 1 ].x );
	return info;
}

} // namespace jkx
