#pragma once

namespace jkx {
constexpr bool BubbleShieldReady( int armor, bool down ) {
	return armor > 100 && !down;
}

constexpr bool BubbleShieldContact( float distanceSquared, bool touchedEnemy ) {
	return touchedEnemy || distanceSquared < 75.0f * 75.0f;
}

// AI_SaberDroid uses four distinct contact windows, even for the two
// attacks sharing LS_A_L2R. Only the strong cut can run during its swing.
constexpr int SaberDroidPower( int swing, int elapsed, int remaining ) {
	switch ( swing ) {
		case 0:
			return elapsed >= 200 && remaining > 200 ? 2 : 0;
		case 1:
			return elapsed >= 200 && remaining > 300 ? 1 : 0;
		case 2:
			return elapsed >= 150 && remaining > 250 ? 1 : 0;
		case 3:
			return elapsed >= 300 && remaining > 200 ? 3 : 0;
		default:
			return 0;
	}
}
}
