#pragma once

namespace jkx {
// AI_SandCreature starts its search at zero, but retains an acquired
// vibration down to the speed of 50 units/sec at 200 units away.
constexpr float SandScore( float speedSquared, float distanceSquared ) {
	return speedSquared - distanceSquared;
}

constexpr bool SandChase( int age, float distanceSquared ) {
	return age <= 3000 && distanceSquared >= 128;
}

constexpr bool SandMiss( float distanceSquared ) {
	return distanceSquared > 100 * 100 && distanceSquared < 500 * 500;
}

constexpr float SandThrow( float distance ) {
	const float force = ( 200 - distance ) * 0.4f + 20;
	return force > 45 ? 45 : force;
}

constexpr bool SandPush( float distance ) {
	return distance < 70;
}
}
