// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// ClientIntermissionThink checks readiness instead of entering SpectatorThink.
// Only neutralize the player's command copy. Match rules still need the real
// attack/item edges, and tracked aim retains its native orientation.
template<class Command> constexpr void IntermissionInputMP( Command &cmd, int scores, bool tracked ) {
	cmd.forwardmove = 0;
	cmd.rightmove	= 0;
	cmd.upmove		= 0;
	cmd.buttons &= scores;
	if ( !tracked ) {
		for ( int i = 0; i < 3; ++i ) {
			cmd.angles[ i ] = 0;
		}
	}
}

} // namespace jkx
