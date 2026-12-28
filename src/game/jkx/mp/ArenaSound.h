// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// saberBackToOwner switches the Outcast loop once, on approach.
// Academy switches immediately, including hilts with returnDamage.
constexpr bool ReturningHumJK2MP( bool humming, float handDistanceSqr ) {
	return humming || handDistanceSqr <= 512.0f * 512.0f;
}

// TRACK_CHANNEL_1 and _4 are independently replaceable one-shots.
// Speed, body enhancements and Seeing occupy 2, 3 and 5 respectively.
constexpr int jumpTrackerMP = 1;
constexpr int rageTrackerMP = 4;

} // namespace jkx
