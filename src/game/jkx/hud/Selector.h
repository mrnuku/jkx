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

// All strips share a centerline at y=440. Each title and mode selects
// its own size, padding and side-icon opacity.
constexpr int StripIconSize( bool force, int offset ) {
	return ( force ? 30 : 40 ) * ( offset ? 1 : 2 );
}

constexpr int StripIconX( bool force, int offset, int pad ) {
	const int side = StripIconSize( force, 1 );
	return 320 + offset * ( side + pad ) - ( offset > 0 ? 0 : side );
}

constexpr float StripIconAlpha( bool opaque, int offset ) {
	return !opaque && offset ? .6f : 1.f;
}

constexpr int InventoryIconX( int offset ) {
	return StripIconX( false, offset, 16 );
}

constexpr int InventoryIconY( int offset ) {
	return 440 - StripIconSize( false, offset ) / 2;
}

constexpr int InventoryIconSize( int offset ) {
	return StripIconSize( false, offset );
}
} // namespace jkx
