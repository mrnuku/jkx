// Copyright (C) 2026 JKX
#pragma once

#include "ForcePowers.h"
#include "../weapon/Switch.h"

namespace jkx {
// A stale pose tag can remain after a timed push. Knockdown, on the
// other hand, owns the weapon until the actual getup transition.
constexpr bool WeaponHandActiveMP( handExtend_t hand, int until, int now, bool grip, bool lightning ) {
	return grip || lightning || KnockedDown( hand ) || ( hand != handExtend_t::None && until >= now );
}

// PM_Weapon returns before decrementing weaponTime. Preserve its remainder
// locally rather than moving the replicated last-shot deadline each frame.
struct weaponHandMP_t {
	bool pending   = false;
	int	 remaining = 0;
	int	 sequence  = 0;
	int	 selectedFrame = -1;
	int	 start	   = 0;

	constexpr void Reconcile( int acknowledged, int until, bool active, int frame = -1 ) {
		// BUTTON_FORCE travels in the usercmd, independently of reliable impulses.
		if ( ( sequence && acknowledged >= sequence ) || ( selectedFrame >= 0 && frame >= selectedFrame ) ) {
			// A refused predicted push must not manufacture WEAPONREADY.
			if ( !active && until < start ) {
				pending	  = false;
				remaining = 0;
			}
			sequence = 0;
			selectedFrame = -1;
		}
	}

	constexpr void Hold( int previous, int deadline, bool clearTime ) {
		if ( !pending ) {
			remaining = deadline > previous ? deadline - previous : 0;
			pending	  = true;
		}
		if ( clearTime ) {
			remaining = 0;
		}
	}

	constexpr void Release( weaponSwitch_t &change, int previous ) {
		if ( pending ) {
			// HANDEXTEND_WEAPONREADY adds 250 before this command ticks.
			change	  = { weaponSwitchPhase_t::Raise, previous + remaining + 250 };
			pending	  = false;
			remaining = 0;
		}
	}
};
}
