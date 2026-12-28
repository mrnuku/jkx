// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/SaberBlade.h"

namespace jkx {
// DoImpact treats a zero origin as a brush with no center to aim at.
// Return water coverage at the top of the target, independent of impact force.
inline bool ObjectContactInWater( idEntity &object, idEntity &other, const idVec3 &direction, idVec3 &toward ) {
	toward = other.IsType( idActor::Type ) ? jkx::OutcastActorOrigin( static_cast<idActor &>( other ) )
										   : other.GetPhysics( )->GetOrigin( );
	if ( toward == vec3_origin ) {
		toward = direction;
	} else {
		toward -= object.GetPhysics( )->GetOrigin( );
		toward.Normalize( );
	}
	const idVec3 top = other.GetPhysics( )->GetAbsBounds( )[ 1 ];
	return ( gameLocal.Contents( &object, top, NULL, mat3_identity, MASK_WATER, &other ) & MASK_WATER ) != 0;
}
}
