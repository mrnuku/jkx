#pragma once

namespace jkx {
// BG_EvaluateTrajectory uses DEFAULT_GRAVITY for TR_GRAVITY in both
// arenas. Local gravity only controls the G_RunObject response.
constexpr float objectGravityMP = 800.0f;

// CreateLaserTrap schedules the first TrapThink after 50 ms. G_RunObject
// overwrites its next deadline with FRAMETIME, even for an empty sweep.
constexpr int MineThinkDelayMP( bool first ) {
	return first ? 50 : 100;
}

constexpr bool MineThinkDueMP( int now, int deadline ) {
	return deadline > 0 && now >= deadline;
}

constexpr float ObjectTravelMP( float lift, float elapsed ) {
	return lift * elapsed - 0.5f * objectGravityMP * elapsed * elapsed;
}

constexpr bool ObjectStopsMP( float gravity, float fraction, float normalZ ) {
	return gravity > 0.0f && fraction < 1.0f && normalZ >= 0.7f;
}
}
