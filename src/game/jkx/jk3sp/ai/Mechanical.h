#pragma once

namespace jkx {
constexpr bool BubbleShieldReady( int armor, bool down ) {
	return armor > 100 && !down;
}

constexpr bool BubbleShieldContact( float distanceSquared, bool touchedEnemy ) {
	return touchedEnemy || distanceSquared < 75.0f * 75.0f;
}

// This patrol samples the two origins, unlike the usual multi-point eye trace.
constexpr bool SaberDroidInRange( float distanceSquared, float yaw, float pitch ) {
	return distanceSquared <= 64 * 64 && yaw >= -90 && yaw <= 90 && pitch >= -45 && pitch <= 45;
}

constexpr bool SaberDroidAdvance( bool close, float distanceSquared, float reach, bool held, int swing ) {
	return ( !close || distanceSquared >= reach * reach ) && ( !held || swing == 3 );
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
