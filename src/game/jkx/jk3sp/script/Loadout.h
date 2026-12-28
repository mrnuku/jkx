// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// ingamewpnselect.menu hides the button as well as both icon layers.
constexpr bool LoadoutWeaponJK3( int story, int index ) {
	if ( index == 3 || index == 5 ) {
		return story >= 7 && story <= 19;
	}
	if ( index == 6 || index == 7 ) {
		return story >= 13 && story <= 19;
	}
	return index >= 0 && index < 11;
}

struct loadoutJK3_t {
	int slots[ 3 ] = { -1, -1, -1 };

	constexpr int Slot( int index ) const {
		for ( int i = 0; i < 3; ++i ) {
			if ( slots[ i ] == index ) {
				return i;
			}
		}
		return -1;
	}

	constexpr bool Toggle( int story, int index ) {
		if ( !LoadoutWeaponJK3( story, index ) ) {
			return false;
		}
		const int held = Slot( index );
		if ( held >= 0 ) {
			slots[ held ] = -1;
			return true;
		}
		// First free slot wins. Removing the first gun leaves the second in place.
		const int vacant = index >= 8 ? 2 : slots[ 0 ] < 0 ? 0 : 1;
		if ( slots[ vacant ] >= 0 ) {
			return false;
		}
		slots[ vacant ] = index;
		return true;
	}

	constexpr bool Complete( int story, int bits ) const {
		int selected = 0;
		for ( int i = 0; i < 3; ++i ) {
			const int index = slots[ i ];
			if ( !LoadoutWeaponJK3( story, index ) || ( index >= 8 ) != ( i == 2 ) || Slot( index ) != i ) {
				return false;
			}
			selected |= 1 << index;
		}
		return bits == selected;
	}
};

}
