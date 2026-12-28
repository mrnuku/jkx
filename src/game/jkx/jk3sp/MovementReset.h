// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// idEntity saves these keys alongside the animator and physics. Never run on restore.
inline void ResetMovementJK3( idPlayer &player ) {
	if ( GameVariant( player.GetGameTitle( ), gameLocal.isMultiplayer ) != gameVariant_t::JK3SP ) {
		return;
	}
	const char *const keys[] = { "jump_pose",			"jump_pose_end",	 "jump_legs_only", "jump_button_held",
								 "jump_extend",			"jump_start_height", "jump_drain_at",  "jump_played_cue",
								 "wall_direction",		"landing_pose",		 "landing_until",  "takeoff_until",
								 "air_direction",		"roll_direction",	 "roll_until",	   "slowMoFall",
								 "force_speed_started", "long_leap_rate" };
	for ( const char *key : keys ) {
		player.spawnArgs.Delete( key );
	}
}
}
