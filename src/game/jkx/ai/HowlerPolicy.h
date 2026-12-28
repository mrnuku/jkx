// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// AI_Howler.cpp measures approach in the horizontal plane. Only Academy
// extends the attack radius, and never against a target already knocked down.
constexpr float HowlerReachSP( bool academy, bool down ) {
	return academy && !down ? 128.0f : 54.0f;
}

constexpr bool HowlerNoticesPlayer( float distanceSquared ) {
	return distanceSquared < 256.0f * 256.0f;
}

constexpr bool HowlerInterrupt( bool academy, bool berserk, int damage ) {
	return academy ? !berserk : damage >= 10;
}

constexpr int HOWLER_PAIN_HOLD	= 2900;
constexpr int HOWLER_BITE_DELAY = 200;

constexpr int HowlerRecovery( float fraction ) {
	return 1700 + int( fraction * 200.0f );
}

// Outcast campaign and Academy arena finish a pending bite even if
// the target steps out of reach. A blocked sight line or an active
// movement goal takes precedence over that clock.
constexpr bool HowlerBite( bool visible, bool hasGoal, float horizontalSquared, bool waiting, bool attackingDone ) {
	return visible && !hasGoal && ( !attackingDone || ( horizontalSquared <= 54.0f * 54.0f && !waiting ) );
}

constexpr bool HowlerRetainJK3SP( int now, int deathTime, int draw ) {
	return now - deathTime <= draw;
}

constexpr int HowlerRetreatAggressionJK3( float distanceSquared, bool safe ) {
	return distanceSquared < 300.0f * 300.0f ? ( safe ? 1 : 3 ) : 0;
}

constexpr bool HowlerContactJK3( int attack, int elapsed, int remaining ) {
	return attack == 1	 ? elapsed >= 800 && remaining > 650
		   : attack == 2 ? elapsed >= 550 && remaining > 350
						 : attack == 3 && elapsed >= 950 && remaining > 1800;
}

} // namespace jkx
