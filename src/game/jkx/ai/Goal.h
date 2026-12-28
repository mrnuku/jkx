// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// NPC_ClearGoal uses SetGoal even for a null destination. The retail
// NPC_SetGoal push has no live caller; do not stack scripted destinations
// when a behavior simply replaces its current goal.
inline idEntity *ClearGoal( jkxNPC &actor ) {
	actor.spawnArgs.SetInt( "goalTime", gameLocal.time );
	const int previous = actor.spawnArgs.GetInt( "lastGoalEntity" );
	actor.spawnArgs.Delete( "lastGoalEntity" );
	idEntityPtr<idEntity> goal;
	if ( !previous || !goal.SetSpawnId( previous ) || !goal.GetEntity( ) || goal->IsHidden( ) ) {
		return NULL;
	}
	return goal.GetEntity( );
}

} // namespace jkx
