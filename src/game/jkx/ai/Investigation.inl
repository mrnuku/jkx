// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// ST_LookAround first faces the actual disturbance, then scans at
// head height. Turning only the body loses the initial vertical gaze.
inline idVec3 InvestigationLook( idActor &actor ) {
	const idDict &spawnArgs = actor.spawnArgs;
	const int	  start		= spawnArgs.GetInt( "pauseTime" );
	const int	  duration	= Max( 1, spawnArgs.GetInt( "investigateUntil" ) - start );
	const int	  quarter	= jkx::InvestigationQuarter( gameLocal.time - start, duration );
	const idVec3  goal		= spawnArgs.GetVector( "investigateGoal" );
	if ( !quarter ) {
		return goal;
	}
	const idVec3 origin = jkx::OutcastActorOrigin( actor );
	idAngles	 facing = ( goal - origin ).ToAngles( );
	facing.yaw += jkx::InvestigationYaw( quarter );
	idVec3 point = origin + facing.ToForward( ) * 64.0f;
	point.z		 = jk2::ActorHeadSpot( actor ).z;
	return point;
}

} // namespace jkx
