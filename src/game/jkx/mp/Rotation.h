// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Outcast checks the explicit .arena tokens. OpenJK Academy also admits
// Jedi Master on FFA maps, supplying its missing saber at a player start.
constexpr bool FreeArenaMP( int rules, bool academy, bool ffa, bool holocron, bool master ) {
	return ffa && ( rules == 0 || ( rules == 1 && holocron ) || ( rules == 2 && ( master || academy ) ) );
}

// G_RefreshNextMap walks forward, wraps once and restarts if this is
// the only map for the game type. Installed ordinals may have gaps.
constexpr bool EarlierArenaMP( int current, int candidate, int best ) {
	if ( candidate < 0 || candidate == current ) {
		return false;
	}
	if ( best < 0 || ( candidate > current ) != ( best > current ) ) {
		return best < 0 || candidate > current;
	}
	return candidate < best;
}

constexpr bool RefreshArenaMP( bool loaded, bool automatic, bool changedMode, bool explicitRotation ) {
	return loaded && !explicitRotation && ( automatic || changedMode );
}

// Outcast Saga and Academy Siege use the native Team DM transport. An automatic nextmap
// must stay in the same retail mode even when both accept that transport.
constexpr bool SameArenaRuleMP( bool teamGame, bool objective, bool candidateObjective ) {
	return !teamGame || objective == candidateObjective;
}

// Only a configured nextmap is voteable. The native database can suggest
// a fallback even if the operator disabled automatic arena rotation.
constexpr bool VoteRotationMP( bool automatic, bool configured, bool playerChoice ) {
	return automatic || configured || playerChoice;
}

constexpr bool DuelChangeMP( bool academy, bool duel, bool power, bool requestedPower ) {
	return academy && ( !duel || power != requestedPower );
}

// Raven quotes an empty argument in the original vote. OpenJK defaults
// Academy to five seconds and limits explicit delays to a minute.
constexpr int RestartSecondsMP( bool academy, bool supplied, int seconds ) {
	if ( !supplied ) {
		return academy ? 5 : 0;
	}
	return seconds < 0 ? 0 : ( academy && seconds > 60 ? 60 : seconds );
}
} // namespace jkx
