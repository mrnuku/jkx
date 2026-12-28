// Copyright (C) 2026 JKX
#pragma once

#include "../common/entity/ObjectContact.h"
#include "ObjectTrajectory.h"

namespace jkx {
inline void ObjectKnockbackMP( idEntity &other, const idVec3 &toward, float force, float gravity ) {
	idPhysics *body = other.GetPhysics( );
	if ( !other.IsType( idActor::Type ) && ( !body->IsPushable( ) || body->IsAtRest( ) ) ) {
		return;
	}
	const float mass	  = other.spawnArgs.GetFloat( "physicsBounce" );
	const float impulse	  = g_knockback.GetFloat( ) * force / ( mass > 0.0f ? mass : 200.0f );
	idVec3		knockback = toward * impulse;
	if ( gravity > 0.0f ) {
		knockback *= 0.8f;
		knockback.z = toward.z * impulse * 1.5f;
	}
	body->SetLinearVelocity( body->GetLinearVelocity( ) + knockback );
}

inline void ObjectContactMP( idEntity &object, idEntity &other, const idVec3 &delta, float gravity ) {
	// G_GetMass adjusts trDelta once, irrespective of elapsed flight time.
	idVec3 direction = delta;
	direction.z -= 0.25f * gravity;
	const float speed  = direction.Normalize( );
	idVec3		toward;
	const bool	water = ObjectContactInWater( object, other, direction, toward );
	const float force = jkx::MineImpactMP( gameLocal.GameVariant( ), speed, direction * toward, water,
										   other.entityNumber, other.spawnArgs.GetInt( "q3_material" ) );
	if ( force == 0.0f ) {
		return;
	}
	if ( other.fl.takedamage ) {
		// Same unarmored MOD_CRUSH attribution as a thrown hilt.
		other.Damage( &object, &object, direction, "damage_hilt_crush_mp", int( force ), INVALID_JOINT );
		return;
	}
	ObjectKnockbackMP( other, toward, force, gravity );
}
}
