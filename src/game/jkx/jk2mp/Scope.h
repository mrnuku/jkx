// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// JK2MP PM_AdjustAttackStates. Only the local view needs a continuous FOV.
struct disruptorScope_t {
	bool active	  = false;
	bool locked	  = false;
	bool held	  = false;
	int	 lockTime = 0;
	int	 stopTime = 0;

	void Update( int now, bool enabled, bool ready, bool button, bool moving ) {
		if ( !enabled ) {
			*this = disruptorScope_t( );
			return;
		}
		if ( ready && button && !held ) {
			if ( !active ) {
				active	 = true;
				locked	 = false;
				lockTime = now + 50;
			} else if ( now > lockTime ) {
				active = false;
			}
		} else if ( ready && active && !locked && !button && now > lockTime ) {
			locked	 = true;
			stopTime = now;
		}
		if ( moving && now > lockTime ) {
			active = false;
		}
		if ( !active ) {
			locked = false;
		}
		held = button;
	}
};
}
