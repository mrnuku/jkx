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

constexpr int InventoryIconX( int offset ) {
	return ( offset > 0 ? 320 : 280 ) + offset * 56;
}

constexpr int InventoryIconY( int offset ) {
	return offset ? 420 : 400;
}

constexpr int InventoryIconSize( int offset ) {
	return offset ? 40 : 80;
}
} // namespace jkx
