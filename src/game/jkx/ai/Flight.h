// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
enum class controlledFlightSP_t {
	NORMAL,
	LOW_GRAVITY,
	JET
};

// PM_ControlledByPlayer requires active possession. A scripted view can
// steer an MT_FLYSWIM actor but does not confer the Academy jet controls.
constexpr controlledFlightSP_t ControlledFlightSP( bool academy, bool timed, bool jet ) {
	return !academy || !timed ? controlledFlightSP_t::NORMAL
		   : jet			  ? controlledFlightSP_t::JET
							  : controlledFlightSP_t::LOW_GRAVITY;
}

constexpr float FlightUpSP( controlledFlightSP_t mode, int up, float scale ) {
	return mode == controlledFlightSP_t::JET		   ? up
		   : mode == controlledFlightSP_t::LOW_GRAVITY ? up * scale * 0.5f
													   : 0.0f;
}

constexpr float FlightDragSP( controlledFlightSP_t mode, int water, float seconds ) {
	const float drop = ( water + ( mode == controlledFlightSP_t::JET ? 1 : 0 ) ) * seconds;
	return drop >= 1 ? 0 : 1 - drop;
}

constexpr float FlightAccelerationSP( controlledFlightSP_t mode, float current, float wish, float seconds ) {
	const float step = ( mode == controlledFlightSP_t::LOW_GRAVITY ? 1 : 8 ) * seconds * wish;
	return current >= wish ? 0 : step < wish - current ? step : wish - current;
}

// Raven's SP ground trace ignores custom gravity-free actors. The arena
// navigator also treats a zero-gravity world as flight. Native FlyMove
// retains a gravity vector for orientation even when it suspends gravity.
constexpr bool FlyingCreature( bool arena, bool flyMove, bool noGravity, float gravityZ, float worldGravity ) {
	return flyMove || noGravity || ( gravityZ >= 0.0f && ( arena || worldGravity > 0.0f ) );
}

constexpr float NavigationHeightJK3MP( bool flying, float delta ) {
	return !flying && delta >= -24.0f && delta <= 24.0f ? 0.0f : delta;
}
}
