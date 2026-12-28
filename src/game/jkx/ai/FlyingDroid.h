// Copyright (C) 2026 JKX
#pragma once

#include "ProbeFlight.h"

namespace jkx {
constexpr float FlightStepHeight( float vertical, float rise ) {
	return rise == 0 ? vertical : ProbeRouteHeight( rise );
}

constexpr bool SentryAdvance( bool visible, float horizontalSquared ) {
	return !visible || int( horizontalSquared ) > 256 * 256;
}

constexpr int SentryDebounce( int skill ) {
	return 250 - skill * 100;
}

constexpr bool SentryReady( bool visible, int now, int deadline ) {
	return visible && now > deadline;
}

constexpr bool SentryBurstOver( int count ) {
	return count > 6;
}

constexpr bool InjectionRange( bool visible, float horizontalSquared ) {
	return visible && int( horizontalSquared ) <= 64 * 64;
}

constexpr bool InjectionHeight( float origin, float bottom, float targetBottom, float targetTop ) {
	return origin >= targetBottom && bottom + 8 < targetTop;
}

constexpr int ScalpelStroke( int angle, bool &down ) {
	if ( down ) {
		if ( angle - 30 < 180 ) {
			down = false;
			return 180;
		}
		return angle - 30;
	}
	if ( angle + 30 >= 360 ) {
		// Raven normalizes the top of the stroke before the next downward step.
		down = true;
		return 0;
	}
	return angle + 30;
}

constexpr float InterrogatorLift( float difference ) {
	return difference < -8 ? -2 : difference > 8 ? 2 : difference;
}
} // namespace jkx
