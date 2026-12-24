#pragma once

namespace jkx {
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
