// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Both campaign AT-ST rigs turn their feet independently of the cockpit.
constexpr float WalkerTravelYawSP( float delta, bool backwards ) {
	if ( delta < -150 || delta > 150 ) {
		return 0;
	}
	const float travel = delta < -60 ? -60 : delta > 60 ? 60 : delta;
	return backwards ? -travel : travel;
}

constexpr float WalkerTargetStepSP( float delta, bool horizontal, float travelDelta ) {
	const float rate = horizontal && travelDelta >= -150 && travelDelta <= 150 ? 5 : 10;
	return delta < -rate ? -rate : delta > rate ? rate : delta;
}

constexpr int WalkerTurnClipSP( float difference, bool moving, bool standing ) {
	return moving || !standing ? 0 : difference > 45 ? 1 : difference < -45 ? -1 : 0;
}

constexpr float WalkerLegStepSP( float difference, bool turning, float progress ) {
	const float excess = difference > 50 ? difference - 50 : difference < -50 ? difference + 50 : 0;
	if ( turning ) {
		return excess + difference * progress;
	}
	if ( excess != 0 ) {
		return excess;
	}
	return difference > 5 ? 5 : difference < -5 ? -5 : difference;
}
} // namespace jkx
