// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// AI_SandCreature starts its search at zero, but retains an acquired
// vibration down to the speed of 50 units/sec at 200 units away.
constexpr float SandScore( float speedSquared, float distanceSquared ) {
	return speedSquared - distanceSquared;
}

// Ground vibrations only have to beat MIN_SCORE while being tracked.
// Initial selection compares against zero, and motionless targets do
// not refresh the movement goal even when the script locks an enemy.
constexpr bool SandTracks( bool locked, bool grounded, float speedSquared, float distanceSquared ) {
	return speedSquared > 0 && ( locked || ( grounded && SandScore( speedSquared, distanceSquared ) >= -37500 ) );
}

constexpr bool SandLeaveTurf( float radius, float currentSquared, float nextSquared ) {
	return radius > 0 && nextSquared > radius * radius && nextSquared > currentSquared;
}

constexpr bool SandSpray( int remaining ) {
	return remaining > 3700 || ( remaining > 1600 && remaining < 1900 );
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
