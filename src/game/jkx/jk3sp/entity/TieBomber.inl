// Copyright (C) 2026 JKX
#include "TieBomb.h"
#include "TieBombPolicy.h"

void jkxFlyby::TieBomberThink( idPlayer &player ) {
	const idVec3 origin	  = GetPhysics( )->GetOrigin( );
	const float	 distance = ( jkx::OutcastActorOrigin( player ) - origin ).Length( );
	if ( jkx::BomberAttack( player.health, distance, attackDebounceTime, gameLocal.time ) ) {
		const idMat3 &axis	= GetPhysics( )->GetAxis( );
		idVec3		  right = -axis[ 1 ];
		right.z -= 0.5f;
		jkx::FlybyBomb( *this, origin - 30.0f * right, FlybyVelocity( axis[ 0 ], 300 ) );
		attackDebounceTime = gameLocal.time + 1000;
	}
}
