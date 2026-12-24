#pragma once

namespace jkx {
// Raven's G_CheckMovingLoopingSounds keeps a blocked motor running.
// Only flyers keep the loop while coasting without a movement command.
constexpr bool MovingLoop( bool active, bool commanded, bool flying, bool drifting ) {
	return active && ( commanded || ( flying && drifting ) );
}
}
