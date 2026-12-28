// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct cloak_t {
	bool carried  = false;
	bool active	  = false;
	int	 fuel	  = 100;
	int	 reduce	  = 0;
	int	 recharge = 0;
	int	 toggle	  = 0;

	// ClientThink_real calls Jedi_Cloak directly for GENCMD_USE_CLOAK.
	// Only EV_USE_ITEM11 passes through ItemUse_UseCloak's fuel and time checks.
	constexpr bool Admit( int now, bool selected ) {
		if ( !carried || ( selected && ( toggle >= now || ( !active && fuel < 5 ) ) ) ) {
			return false;
		}
		if ( selected ) {
			toggle = now + 1000;
		}
		return true;
	}

	// G_RunFrame keeps the two clocks independently, even across a toggle.
	constexpr bool Update( int now ) {
		if ( active ) {
			if ( reduce < now ) {
				reduce = now + 200;
				if ( fuel > 0 ) {
					--fuel;
				}
				return fuel > 0;
			}
		} else if ( fuel < 100 && recharge < now ) {
			++fuel;
			recharge = now + 150;
		}
		return active;
	}
};
}
