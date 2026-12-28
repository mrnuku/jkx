// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// Both campaign NPCs use a strict speech deadline. Check it before
// drawing the event, even when the voice channel will decline playback.
template<class Random> constexpr int JediDeflectEventSP( Random &draw, int health, int now, int blockedUntil ) {
	return health > 0 && now > blockedUntil ? 1 + draw( 3 ) : 0;
}

struct jediClashResponse_t {
	int aggression;
	int style;
};

// Jedi_CombatTimersUpdate. Advance on a knockaway with a faster cut.
// Ordinary parries make independent decisions about distance and stance.
template<class Random> constexpr jediClashResponse_t JediParryResponse( Random &draw, bool advance ) {
	if ( advance ) {
		return { 1, -1 };
	}
	const int aggression = draw( 2 ) ? 0 : -1;
	const int style		 = draw( 2 ) ? 0 : -1;
	return { aggression, style };
}

// A guard break forces a stronger stance. Back off further if disarmed.
template<class Random> constexpr jediClashResponse_t JediBlockedResponse( Random &draw, bool broken, bool inFlight ) {
	if ( broken ) {
		return { inFlight ? -5 : -2, 1 };
	}
	const int aggression = draw( 3 ) ? 0 : -1;
	const int style		 = draw( 2 ) ? 0 : 1;
	return { aggression, style };
}

}
