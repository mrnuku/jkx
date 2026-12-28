// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr bool BeastRoarReadyJK3( bool rancor, int wait, int now ) {
	return rancor ? wait == 0 : wait < now;
}

// Only the switch to all fours needs a visible target. Run timers
// preserve the current gait even if the target crosses a threshold.
constexpr int WampaPaceJK3( bool arena, bool visible, float distance, int speed ) {
	if ( visible && distance > ( arena ? 384 : 350 ) && speed == ( arena ? 180 : 200 ) ) {
		return 1;
	}
	if ( distance > ( arena ? 256 : 200 ) && speed == 300 ) {
		return 2;
	}
	return distance < ( arena ? 128 : 100 ) ? 3 : 0;
}

// Both beast defaults try a replacement immediately on invalidation, but
// may continue attacking the body. Roll the timeout again on each check.
constexpr bool BeastLostEnemyJK3( int now, int deathTime, int delay ) {
	return now - deathTime > delay;
}

constexpr bool BeastChargeRangeJK3( bool wampa, float distance, float scale ) {
	return wampa ? distance >= 270 && distance <= 430 : distance >= 170 * scale && distance <= 330 * scale;
}

constexpr int BeastHeightBandJK3( float height, float scale ) {
	return height >= 128 * scale ? 2 : height >= 64 * scale ? 1 : 0;
}

constexpr int RancorSwingJK3( bool doubleSwing, int remaining ) {
	if ( doubleSwing ) {
		return remaining >= 750 && remaining <= 1300 ? -1 : remaining >= 1700 && remaining <= 2300 ? 1 : 0;
	}
	return remaining >= 1100 && remaining <= 1550 ? 1 : 0;
}

constexpr bool BeastCanFlinchJK3( int health, bool sameKind ) {
	return health > 100 || sameKind;
}

} // namespace jkx
