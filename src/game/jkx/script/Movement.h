// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Q3_SetVelocity adds an impulse, even though its name suggests assignment.
// Refresh the movement lock on every axis so successive script calls compose.
inline bool SetScriptVelocity( idActor &actor, const char *field, float value ) {
	int axis;
	if ( !idStr::Icmp( field, "SET_XVELOCITY" ) ) {
		axis = 0;
	} else if ( !idStr::Icmp( field, "SET_YVELOCITY" ) ) {
		axis = 1;
	} else if ( !idStr::Icmp( field, "SET_ZVELOCITY" ) ) {
		axis = 2;
	} else {
		return false;
	}
	idVec3 velocity = actor.GetPhysics( )->GetLinearVelocity( );
	velocity[ axis ] += value;
	if ( FLOAT_IS_NAN( velocity[ axis ] ) || FLOAT_IS_INF( velocity[ axis ] ) ) {
		return false;
	}
	actor.GetPhysics( )->SetLinearVelocity( velocity );
	if ( actor.IsType( idPlayer::Type ) ) {
		static_cast<idPhysics_Player *>( static_cast<idPlayer &>( actor ).GetPlayerPhysics( ) )
			->SetKnockBack( 500, true );
	} else {
		actor.spawnArgs.SetInt( "scriptVelocityUntil", gameLocal.time + 500 );
	}
	return true;
}

}
