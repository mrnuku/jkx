// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_Draw2D chooses the newest arena strip. Ties belong to the weapon
// first, then inventory. Campaign commands cancel the previous strip.
struct selector_t {
	int	 end;
	bool inventory;
	bool force;

	constexpr selector_t( int weaponEnd, int itemEnd, int forceEnd )
		: end( itemEnd > weaponEnd ? itemEnd : weaponEnd ), inventory( itemEnd > weaponEnd ), force( forceEnd > end ) {
		if ( force ) {
			end		  = forceEnd;
			inventory = false;
		}
	}

	constexpr bool Visible( int now ) const {
		return end > 0 && now <= end;
	}
};
} // namespace jkx
