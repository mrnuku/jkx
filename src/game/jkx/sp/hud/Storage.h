#pragma once

#include "../../hud/MenuCondition.h"

namespace jkx {
constexpr int StorageFirst = 16;

constexpr int StorageRows( bool academy ) {
	return academy ? 11 : 14;
}

constexpr int StorageLimit( int count, bool academy ) {
	return count > StorageRows( academy ) ? count - StorageRows( academy ) : 0;
}

constexpr int StorageThumb( bool academy, int height, int count, int first ) {
	const int limit = StorageLimit( count, academy );
	const int thumb = 17 + ( limit ? first * ( height - 50 ) / limit : 0 );
	// Item_ListBox_Paint keeps a pixel between the thumb and down arrow.
	return thumb > height - 34 ? height - 34 : thumb;
}

// Both campaign lists set notselectable. Item_ListBox_HandleKey scrolls
// the window without replacing the selected save or its description.
constexpr bool StorageScroll( const char *op, bool academy, int count, int &first ) {
	const int limit = StorageLimit( count, academy );
	if ( MenuEqual( op, "home" ) ) {
		first = 0;
	} else if ( MenuEqual( op, "end" ) ) {
		first = limit;
	} else {
		const bool up	  = MenuEqual( op, "up" ) || MenuEqual( op, "wheelup" );
		const bool down	  = MenuEqual( op, "down" ) || MenuEqual( op, "wheeldown" );
		const bool pageUp = MenuEqual( op, "pageup" );
		if ( !up && !down && !pageUp && !MenuEqual( op, "pagedown" ) ) {
			return false;
		}
		const int step = up || down ? 1 : StorageRows( academy );
		first += up || pageUp ? -step : step;
		first = first < 0 ? 0 : first > limit ? limit : first;
	}
	return true;
}

constexpr int StoragePick( int y, int height, bool academy, int count, int first ) {
	const int rows	  = StorageRows( academy );
	const int padding = 16 - ( height - 2 - rows * 16 );
	if ( y <= 0 || y >= height - padding ) {
		return -1;
	}
	const int row	= ( y - 2 ) / 16;
	const int index = first + ( row < rows ? row : rows - 1 );
	return index < count ? index : -1;
}

// ReadSaveDirectory keeps auto out of the list. Only Resume Mission
// can select it. Saving always allocates a fresh slot.
constexpr bool StorageEnabled( int row, bool academy, bool saving, bool selected, bool resume ) {
	switch ( row ) {
		case 1:
			return saving;
		case 2:
			return true;
		case 4:
			return saving || selected;
		case 5:
			return selected;
		case 6:
			return !saving && resume;
		case 8:
			return academy;
		default:
			return false;
	}
}

constexpr bool StorageDoubleClick( bool saving, int previous, int current, int elapsed ) {
	return !saving && current >= 0 && current == previous && elapsed >= 0 && elapsed < 300;
}
}
