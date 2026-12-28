// Copyright (C) 2026 JKX
#pragma once
#include "ThrowPolicy.h"
#include "../../force/ThrowImpulse.h"
#include "../../mp/Player.h"

namespace jkx {
inline bool ArenaKnockDownableJK3MP( idActor &target ) {
	const bool emplaced = target.IsType( jkxMultiplayerPlayer::Type )
							  ? static_cast<jkxMultiplayerPlayer &>( target ).UsingEmplaced( )
							  : target.spawnArgs.GetInt( "emplacedIndex" ) != 0;
	return KnockDownableJK3MP( target.IsInVehicle( ), emplaced );
}

inline void ArenaThrowJK3MP( idActor &target, const idVec3 &direction, float strength, bool fall ) {
	idPhysics &physics = *target.GetPhysics( );
	idVec3	   impulse =
		direction * ThrowSpeedSP( g_knockback.GetFloat( ), strength, target.spawnArgs.GetFloat( "physicsBounce" ) );
	if ( g_gravity.GetFloat( ) > 0 ) {
		impulse.x *= 0.8f;
		impulse.y *= 0.8f;
		impulse.z *= 1.5f;
	}
	physics.SetLinearVelocity( physics.GetLinearVelocity( ) + impulse );
	const int hold = ThrowHoldSP( strength );
	if ( target.IsType( jkxNPC::Type ) ) {
		static_cast<jkxNPC &>( target ).ApplyThrowJK3MP( hold, fall );
	} else if ( target.IsType( jkxMultiplayerPlayer::Type ) ) {
		jkxMultiplayerPlayer &player = static_cast<jkxMultiplayerPlayer &>( target );
		static_cast<idPhysics_Player *>( player.GetPlayerPhysics( ) )->SetKnockBack( hold );
		if ( fall && target.health > 0 && ArenaKnockDownableJK3MP( target ) ) {
			player.KnockDown( );
		}
	}
}
} // namespace jkx
