#pragma once

#include "../../hud/MenuRect.h"

namespace jkx {
struct botMenu_t {
	int	 name  = 0;
	int	 skill = 0;
	bool blue  = false;

	// Both Create Server pages interleave blue first and red second.
	static constexpr int Slot( int row, bool blue, int limit ) {
		if ( row < 1 || row > 8 ) {
			return 0;
		}
		const int slot = row * 2 - ( blue ? 1 : 0 );
		return slot <= limit ? slot : 0;
	}

	static constexpr int RosterIndex( int value, int count ) {
		return value >= 2 && value - 2 < count ? value - 2 : -1;
	}

	static constexpr int Hit( int x, int y, bool teams ) {
		if ( !MenuRect( x, y, 105, 40, 240, 128 ) ) {
			return -2;
		}
		for ( int row = 0; row < 3; ++row ) {
			if ( ( row != 1 || teams ) && MenuRect( x, y, 107, 44 + 30 * row, 236, 30 ) ) {
				return row;
			}
		}
		return MenuRect( x, y, 125, 134, 200, 30 ) ? 3 : -1;
	}

	static constexpr int Focus( int row, int direction, bool teams ) {
		do {
			row = ( row + direction + 4 ) % 4;
		} while ( row == 1 && !teams );
		return row;
	}

	constexpr void Cycle( int row, int direction, int count, bool teams ) {
		if ( row == 0 && count > 0 ) {
			name = ( name + count + direction ) % count;
		} else if ( row == 1 && teams ) {
			blue = !blue;
		} else if ( row == 2 ) {
			skill = ( skill + 5 + direction ) % 5;
		}
	}
};
}
