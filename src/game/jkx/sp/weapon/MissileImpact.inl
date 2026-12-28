// Copyright (C) 2026 JKX
#pragma once

#include "MissileImpact.h"
#include "../../OutcastRandom.h"
#include "../../weapon/JK2CombatPolicy.h"

namespace jkx {
// NPC_senses::InFront flattens both the view and the missile displacement.
inline bool InGuardConeSP( const idActor &wielder, const idVec3 &position ) {
	const float yaw	   = wielder.IsType( idPlayer::Type ) ? static_cast<const idPlayer &>( wielder ).viewAngles.yaw
														  : wielder.viewAxis.ToAngles( ).yaw;
	idVec3		source = position - wielder.GetPhysics( )->GetOrigin( );
	source.z		   = 0.0f;
	source.Normalize( );
	return GuardFacesMissileSP( idAngles( 0, yaw, 0 ).ToForward( ) * source );
}

inline bool SkipGuardSP( const idActor &wielder, const idVec3 &start ) {
	const gameVariant_t variant = GameVariant( wielder.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant != gameVariant_t::JK2SP && variant != gameVariant_t::JK3SP ) {
		return false;
	}
	if ( variant == gameVariant_t::JK3SP ) {
		const int defense = idMath::ClampInt( 0, 3, wielder.spawnArgs.GetInt( "saber_defense" ) );
		if ( jk2::RandomInteger( gameLocal.random, GuardDrawBoundJK3SP( defense ) ) == 0 ) {
			return true;
		}
	}
	return !InGuardConeSP( wielder, start );
}

template<class Random> inline bool ReflectBoltSP( const idActor &wielder, Random &random, int defense ) {
	if ( GameVariant( wielder.GetGameTitle( ), gameLocal.isMultiplayer ) != gameVariant_t::JK3SP ) {
		return jk2::ReflectSaberBolt( random, defense );
	}
	const int speed = wielder.spawnArgs.GetInt( "force_speed_until" ) > gameLocal.time
						  ? wielder.spawnArgs.GetInt( "force_speed_level" )
						  : 0;
	return random( ReflectionChanceJK3SP( defense, speed ) + 1 ) != 0;
}
} // namespace jkx
