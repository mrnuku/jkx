// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Jedi_CombatDistance makes this roll independently of the earlier
// long-distance choice. Known and active powers are tested after the rolls.
constexpr bool JediRageCandidate( int aggression, int health, int maxHealth, int random0to10 ) {
	return aggression > 5 + random0to10 && health < maxHealth * 0.75f;
}

constexpr int JediRageDelta( int aggression, int random0to4 ) {
	return 10 - aggression + random0to4 - 2;
}

constexpr int JediRageStopDelta( int random0to5 ) {
	return random0to5 - 5;
}

// Raven resets these timers before ForceRage checks recovery and reserve.
// A zero duration means the current time, not an absent timer.
template<class Args> inline void JediRageTimers( Args &args, int now ) {
	const char *const keys[] = { "roamTime",		  "chatter",  "walking",	"taunting",
								 "jumpChaseDebounce", "movenone", "movecenter", "noturn" };
	for ( const char *key : keys ) {
		args.SetInt( key, now );
	}
}
} // namespace jkx
