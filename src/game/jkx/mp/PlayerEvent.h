#pragma once

namespace jkx {
// CG_EntityEvent checks the listener's cg_jumpSounds in Academy only.
// The native EVENT_JUMP carries a spawn id, but no movement command.
// Local predictions already played the takeoff and must skip its echo.
constexpr bool JumpVoiceMP( bool academy, bool enabled, bool received, bool local ) {
	return ( !academy || enabled ) && !( received && local );
}

// PMF_JUMPED covers a single physics tick. Only a fresh, non-duplicated
// command can positively identify a missed local takeoff. An absent flag
// says nothing about a skipped tick or an independent saber hop.
constexpr bool SnapshotJumpMP( bool jumped, bool sameCommand, int command, int processed, int snapshot, int now ) {
	return jumped && sameCommand && command >= 0 && command == processed && processed == snapshot && snapshot == now;
}

// Native player events carry server time and life rather than a global
// player-state sequence. Compare each independent stream: e.g. a fall
// must not recapture its camera origin on a duplicate, while a changed
// volume on that same command must replace the preceding assignment.
struct playerEventMP_t {
	int life  = 0;
	int time  = -1;
	int value = 0;

	constexpr bool Admit( int currentLife, int incomingLife, int sent, int incomingValue ) {
		if ( incomingLife <= 0 || incomingLife < currentLife || incomingLife < life || sent < 0 ||
			 ( incomingLife == life && ( sent < time || ( sent == time && incomingValue == value ) ) ) ) {
			return false;
		}
		life  = incomingLife;
		time  = sent;
		value = incomingValue;
		return true;
	}
};
}
