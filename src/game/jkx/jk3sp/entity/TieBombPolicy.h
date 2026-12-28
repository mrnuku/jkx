// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr bool BomberAttack( int playerHealth, float distance, int deadline, int now ) {
	return playerHealth > 0 && distance < 1600.0f && deadline < now;
}

constexpr int TieBombTick( int previous ) {
	return previous + 100;
}

constexpr bool TieBombTouch( float fraction, bool exploded ) {
	return !exploded && fraction < 1.0f;
}

constexpr bool TieBombSettle( float gravity, float normalZ ) {
	return gravity > 0.0f && normalZ >= 0.7f;
}

constexpr int TIE_BOMB_TRAIL_MS = 1000;

// AddLoopedEffects plays a due pulse before testing the end time.
// Schedule the next one from actual delivery, never catch up in a burst.
constexpr int TieBombNextPulse( int now, int stopTime, int interval ) {
	return now <= stopTime && interval > 0 && interval <= 1000000 ? interval + 1 : 0;
}

constexpr int TIE_BOMB_DAMAGE = 900;
constexpr int TIE_BOMB_RADIUS = 500;

} // namespace jkx
