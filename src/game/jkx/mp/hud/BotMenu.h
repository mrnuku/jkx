// Copyright (C) 2026 JKX
#pragma once

#include "../../hud/MenuRect.h"
#include "../../../../framework/ArenaDraft.h"

namespace jkx {
struct botMenu_t {
	int	 name  = 0;
	int	 skill = 0;
	bool blue  = false;

	// Both Create Server pages interleave blue first and red second.
	static constexpr int Slot( int row, bool blue, int limit ) {
		return ArenaSlot( row, blue, limit );
	}

	static constexpr int RosterIndex( int value, int count ) {
		return ArenaBotIndex( value, count );
	}

	static constexpr int RowTop( int row ) {
		return 45 + 30 * row;
	}

	// Item_OwnerDraw_Paint starts after the measured textRect. Both
	// ingame_addbot pages align the caption's right edge to textalignx.
	static constexpr int LabelEnd( bool academy ) {
		return 108 + ( academy ? 80 : 60 );
	}

	static constexpr int ValueLeft( bool academy, bool hasCaption ) {
		return LabelEnd( academy ) + ( hasCaption ? 8 : 0 );
	}

	static constexpr int Hit( int x, int y, bool teams ) {
		if ( !MenuRect( x, y, 105, 40, 240, 128 ) ) {
			return -2;
		}
		for ( int row = 0; row < 3; ++row ) {
			if ( ( row != 1 || teams ) && MenuRect( x, y, 108, RowTop( row ), 236, 30 ) ) {
				return row;
			}
		}
		return MenuRect( x, y, 126, RowTop( 3 ), 200, 30 ) ? 3 : -1;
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
