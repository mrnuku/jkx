#pragma once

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
		if ( x < 105 || x >= 345 || y < 40 || y >= 168 ) {
			return -2;
		}
		if ( y >= 134 ) {
			return x >= 125 && x < 325 && y < 164 ? 3 : -1;
		}
		if ( x < 107 || x >= 343 || y < 44 ) {
			return -1;
		}
		const int row = ( y - 44 ) / 30;
		return row == 1 && !teams ? -1 : row;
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
