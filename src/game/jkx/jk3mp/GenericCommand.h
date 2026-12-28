// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// ClientThink_real compares only the previous generic command, including
// failed attempts. Use local impulse identities, not new wire values.
struct genericCommandJK3MP_t {
	int last  = 0;
	int until = 0;

	// Gestures arrive as emotes, outside the positive impulse number range.
	static constexpr int Gesture( int taunt ) {
		return -1 - taunt;
	}

	constexpr bool Admit( int command, int now ) {
		if ( !command || ( command == last && now <= until ) ) {
			return false;
		}
		last = command;
		// Push and pull change the command identity but leave the previous
		// deadline intact. Raven actually adds 300 ms for every other command.
		if ( command != 54 && command != 55 ) {
			until = now + 300;
		}
		return true;
	}
};
}
