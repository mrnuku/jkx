#pragma once

namespace jkx {
// BG_EvaluateTrajectory uses DEFAULT_GRAVITY for TR_GRAVITY in both
// arenas. Local gravity only controls the G_RunObject response.
constexpr float objectGravityMP = 800.0f;

constexpr float ObjectTravelMP( float lift, float elapsed ) {
	return lift * elapsed - 0.5f * objectGravityMP * elapsed * elapsed;
}

constexpr bool ObjectStopsMP( float gravity, float fraction, float normalZ ) {
	return gravity > 0.0f && fraction < 1.0f && normalZ >= 0.7f;
}
}
