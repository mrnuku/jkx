// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int TURRET_START_DELAY   = 500;
constexpr int TURRET_FIRE_DELAY	   = 1400;
constexpr int TURRET_PING_DURATION = 5000;
constexpr int TURRET_PING_INTERVAL = 1000;

constexpr float TurretPitch( bool floorMounted, float pitch ) {
	return floorMounted ? -pitch : pitch;
}

constexpr int TurretDisruptedUntil( int now, float random01, int base = 800 ) {
	return now + base + int( random01 * 500.0f );
}

constexpr int TurretLossDeadline( int now, float random01 ) {
	// Keep the target for at least two seconds after the last clear trace
	// to avoid rapid startup and shutdown when cover breaks line of sight.
	return now + 2000 + int( random01 * 150.0f );
}

constexpr bool TurretFireReady( int now, int setTime, int attackDebounceTime ) {
	return setTime < now && attackDebounceTime < now;
}

constexpr int TurretIntervalSP( int wait, bool turbo, float random01 ) {
	return wait ? wait : turbo ? 500 : 150 + int( random01 * 55.0f );
}

constexpr bool TurretRetaliatesSP( bool academy, bool hasEnemy ) {
	return academy && !hasEnemy;
}

constexpr int TurretEyeOffset( bool floorMounted, bool acquiring ) {
	return floorMounted ? -15 : acquiring ? 5 : -5;
}

} // namespace jkx
