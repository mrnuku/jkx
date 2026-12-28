// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// PM_AddTouchEnt and ClientImpacts count a solid once even when the feet
// and several slide planes touch it. Trigger volumes have their own pass.
struct movementContacts_t {
	static constexpr int maxTouch = 32;
	int					 numTouch = 0;
	int					 touchEnts[ maxTouch ];

	constexpr bool AddTouchEnt( int entityNum, int world ) {
		if ( entityNum == world || numTouch == maxTouch ) {
			return false;
		}
		for ( int i = 0; i < numTouch; ++i ) {
			if ( touchEnts[ i ] == entityNum ) {
				return false;
			}
		}
		touchEnts[ numTouch++ ] = entityNum;
		return true;
	}
};
} // namespace jkx
