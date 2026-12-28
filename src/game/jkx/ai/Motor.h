// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Raven's G_CheckMovingLoopingSounds keeps a blocked motor running.
// Only flyers keep the loop while coasting without a movement command.
constexpr bool MotorStarted( bool localPlayback, bool serverBroadcast ) {
	return localPlayback || serverBroadcast;
}

constexpr bool MovingLoop( bool active, bool commanded, bool flying, bool drifting ) {
	return active && ( commanded || ( flying && drifting ) );
}

// CG_EntityEffects in Academy SP alone suppresses loopSound on EF_NODRAW.
// Outcast can still play a motor on a moving invisible actor.
constexpr bool MotorAudibleSP( bool academy, bool hidden ) {
	return !academy || !hidden;
}

// Sentry and Interrogator keep their current hover choice at rest.
// Visibility mutes playback without replacing the selected loop.
constexpr int HoverPlaybackSP( int requested, bool academy, bool hidden, bool alive ) {
	return alive && MotorAudibleSP( academy, hidden ) ? requested : 0;
}
}
