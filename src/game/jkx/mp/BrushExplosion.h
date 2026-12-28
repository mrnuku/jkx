// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
inline void BrushSplash( idEntity &brush, const idVec3 &origin ) {
	const float radius = brush.spawnArgs.GetFloat( "splashRadius" );
	const float amount = brush.spawnArgs.GetFloat( "splashDamage" );
	if ( radius > 0 && amount > 0 ) {
		idEntity *nearby[ MAX_GENTITIES ];
		const int count = gameLocal.EntitiesTouchingBounds( &brush, idBounds( origin ).Expand( radius ), MASK_ALL,
															nearby, MAX_GENTITIES );
		for ( int i = 0; i < count; ++i ) {
			idEntity *victim = nearby[ i ];
			if ( victim == &brush || !victim->fl.takedamage ) {
				continue;
			}
			idVec3	  direction;
			const int points = gameLocal.RadiusDamagePoints( origin, &brush, *victim, radius, amount, direction );
			if ( points > 0 ) {
				idActor	  *actor = idActor::UsesDamageImpulse( *victim ) ? static_cast<idActor *>( victim ) : NULL;
				const bool priorRadius = actor && actor->radiusDamage;
				if ( actor ) {
					actor->radiusDamage = true;
				}
				victim->Damage( &brush, &brush, direction, "damage_rotating_splash", points, INVALID_JOINT );
				if ( actor ) {
					actor->radiusDamage = priorRadius;
				}
			}
		}
	}
}
}
