// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int DroidShockDeadline( int now ) {
	return now + 3000;
}

constexpr float DroidWeave( bool patrol, float amplitude ) {
	return patrol ? amplitude : 5.0f;
}

enum class droidPain_t {
	None,
	Spin,
	Head
};

// NPC_Droid_Pain. Campaign R2 and attached arena droids keep their domes. ALWAYSDIE
// suppresses a head loss without falling through to ordinary spin.
// The generic pain callback still follows the mechanical reaction.
constexpr droidPain_t DroidPain( bool demp, bool passed, int health, int flags, bool spinning, bool keepHead = false ) {
	if ( !demp && !passed ) {
		return droidPain_t::None;
	}
	if ( keepHead || ( !demp && health >= 30 ) ) {
		return droidPain_t::Spin;
	}
	return ( flags & 2 ) || spinning ? droidPain_t::None : droidPain_t::Head;
}

constexpr const char *DroidTurn( float currentMinusDesired ) {
	return currentMinusDesired < -20 ? "BOTH_TURN_LEFT1" : currentMinusDesired > 20 ? "BOTH_TURN_RIGHT1" : "BOTH_RUN1";
}

// G_DroidSounds only rolls aboard a vehicle. Droid_Patrol always
// speaks on its route when the timer expires.
template<class Random> constexpr bool DroidNoiseDueJK3MP( int now, int deadline, bool passenger, Random &random ) {
	return deadline < now && ( !passenger || !random( 21 ) );
}

constexpr int DroidChatterCount( bool r5, bool gonk ) {
	return r5 ? 4 : gonk ? 2 : 3;
}

constexpr bool IgnoreDroidPainSP( bool academy, bool ignorePain ) {
	// Only Academy exits before even the class-specific reaction.
	return academy && ignorePain;
}

} // namespace jkx
