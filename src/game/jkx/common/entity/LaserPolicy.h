// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr float LASER_RANGE = 2048.0f;

constexpr int LaserDamage( int damage ) {
	return damage ? damage : 1;
}

constexpr bool LaserHit( float fraction, int entityNum, int maxNormal ) {
	// All four target_laser_think implementations test the entity number
	// as a boolean. Slot zero blocks the trace without taking damage.
	return fraction < 1.0f && entityNum > 0 && entityNum < maxNormal;
}

} // namespace jkx
