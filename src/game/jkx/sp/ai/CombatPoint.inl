// Copyright (C) 2026 JKX
#pragma once

#include "CombatPoint.h"

namespace jkx {

inline bool CombatPointFree( const idAI &actor, const idEntity &point ) {
	idEntityPtr<idEntity> owner;
	owner.SetSpawnId( point.spawnArgs.GetInt( "cp_occupant" ) );
	const idEntity *holder = owner.GetEntity( );
	return !holder ||
		   AvailableCombatPointSP( gameLocal.GetSpawnId( &actor ), gameLocal.GetSpawnId( &point ), owner.GetSpawnId( ),
								   holder->spawnArgs.GetInt( "cp_point" ), holder->health > 0, holder->IsHidden( ) );
}

inline bool OwnsCombatPoint( const idAI &actor, const idEntity &point ) {
	return OwnsCombatPointSP( gameLocal.GetSpawnId( &actor ), gameLocal.GetSpawnId( &point ),
							  point.spawnArgs.GetInt( "cp_occupant" ), actor.spawnArgs.GetInt( "cp_point" ) );
}

inline bool ReserveCombatPoint( idAI &actor, idEntity &point, const idEntity *target ) {
	if ( ( gameLocal.isMultiplayer &&
		   ( !gameLocal.isServer || actor.GetGameTitle( ) != GAME_JK3 || actor.GetInstance( ) != point.GetInstance( ) ||
			 ( target && actor.GetInstance( ) != target->GetInstance( ) ) ) ) ||
		 actor.GetGameTitle( ) == TITLE_UNSET || actor.health <= 0 || !point.spawnArgs.GetBool( "combat_point" ) ||
		 !CombatPointFree( actor, point ) ) {
		return false;
	}
	const int next	   = gameLocal.GetSpawnId( &point );
	const int previous = actor.spawnArgs.GetInt( "cp_point" );
	if ( previous && previous != next ) {
		actor.ReleaseCombatPoint( );
	}
	point.spawnArgs.SetInt( "cp_occupant", gameLocal.GetSpawnId( &actor ) );
	actor.spawnArgs.SetInt( "cp_point", next );
	actor.spawnArgs.SetInt( "cp_enemy", target ? gameLocal.GetSpawnId( target ) : 0 );
	return true;
}

// Only failed movement and the donor's blocked route exclude a point from
// the next search. Normal cancellation is not a failure of the location.
inline void FailCombatPoint( idAI &actor ) {
	const int point = actor.spawnArgs.GetInt( "cp_point" );
	if ( point ) {
		actor.spawnArgs.SetInt( "cp_failed", point );
	}
	actor.ReleaseCombatPoint( );
}

} // namespace jkx
