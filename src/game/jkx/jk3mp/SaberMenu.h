// Copyright (C) 2026 JKX
#pragma once
#include "../hud/MenuRect.h"
#include "../jk3/hud/MenuTransition.h"

class idUserInterface;

namespace jkx {
enum class saberListKey_t {
	Up,
	Down,
	PageUp,
	PageDown,
	Home,
	End
};

// ui/jamp/ingame_saber.menu. List scroll position and selected hilt are
// independent: the wheel can move a selection completely out of view.
struct saberListMP_t {
	// Menu_UpdatePosition and Item_SetScreenCoords each add one border.
	// Item_ListBox_OverLB starts one unit right of the painted scrollbar.
	static constexpr int left		= 307;
	static constexpr int width		= 160;
	static constexpr int scrollbarX = left + width - 16;

	int top;
	int height;
	int count;
	int selected;
	int first;

	constexpr int Rows( ) const {
		return height / 16;
	}

	constexpr int MaxScroll( ) const {
		return count > Rows( ) ? count - Rows( ) : 0;
	}

	constexpr int Clamp( int value ) const {
		return value < 0 ? 0 : value > MaxScroll( ) ? MaxScroll( ) : value;
	}

	constexpr int Reveal( ) const {
		return Clamp( selected < first ? selected : selected >= first + Rows( ) ? selected - Rows( ) + 1 : first );
	}

	// Item_ListBox_HandleKey leaves Home/End independent of the feeder
	// selection. Arrows at either endpoint fall through to Menu_HandleKey.
	constexpr bool Navigate( saberListKey_t key, int cursor ) {
		if ( selected < 0 || selected >= count ) {
			return false;
		}
		if ( key == saberListKey_t::Home || key == saberListKey_t::End ) {
			first = key == saberListKey_t::Home ? 0 : MaxScroll( );
			return true;
		}
		const bool page = key == saberListKey_t::PageUp || key == saberListKey_t::PageDown;
		const bool up	= key == saberListKey_t::Up || key == saberListKey_t::PageUp;
		const int  next = ( cursor < 0 ? selected : cursor ) + ( up ? -1 : 1 ) * ( page ? Rows( ) : 1 );
		if ( !page && ( next < 0 || next >= count ) ) {
			return false;
		}
		selected = next < 0 ? 0 : next >= count ? count - 1 : next;
		first	 = Reveal( );
		return true;
	}

	constexpr int Thumb( ) const {
		return top + 17 + ( MaxScroll( ) ? first * ( height - 50 ) / MaxScroll( ) : 0 );
	}

	constexpr int Drag( int y ) const {
		return Clamp( ( y - top - 25 ) * MaxScroll( ) / ( height - 50 ) );
	}

	constexpr int Index( int y ) const {
		// Item_ListBox_Paint records drawPadding when the next row won't fit.
		const int padding = count - first >= Rows( ) ? 16 - ( height - 2 - Rows( ) * 16 ) : 0;
		const int row	  = ( y - top - 2 ) / 16;
		return y > top && y < top + height - padding && row < Rows( ) && first + row < count ? first + row : -1;
	}
};

constexpr saberListMP_t SaberHiltListMP( bool dual, int hand, int first ) {
	return { dual ? 92 + hand * 70 : 98, dual ? 55 : 120, 0, -1, first };
}

constexpr int SaberTypeHitMP( int x, int y ) {
	for ( int i = 0; i < 3; ++i ) {
		if ( MenuRect( x, y, 121, 113 + 16 * i, 160, 16 ) ) {
			return i;
		}
	}
	return -1;
}

constexpr bool SaberApplyHitMP( int x, int y ) {
	return MenuRect( x, y, 266, 401, 110, 32 );
}

constexpr int SaberSwatchMP( int index ) {
	constexpr int colors[] = { 4, 3, 1, 5, 2, 0 };
	return index >= 0 && index < 6 ? colors[ index ] : -1;
}

constexpr int SaberColorHitMP( int hand, int x, int y ) {
	for ( int i = 0; i < 6; ++i ) {
		if ( MenuRect( x, y, ( hand ? 377 : 122 ) + 25 * i, 239, 24, 24 ) ) {
			return i;
		}
	}
	return -1;
}

constexpr bool SaberOutsideMP( int x, int y ) {
	return !MenuRect( x, y, 105, 40, 430, 425 );
}

struct saberMenu_t {
	mutable idUserInterface	 *document = NULL;
	mutable saberTransition_t motion{ true };
	void Open( );
	void Cycle( int row, int direction );
	bool Select( int row, int index, bool popup = true );
	bool NavigateHilt( int row, saberListKey_t key );
	saberListMP_t List( int row ) const;
	int Hit( int &index ) const;
	void Scroll( int row, int delta );
	void Move( int dx, int dy );
	bool Apply( );
	const char *Value( int row ) const;
	const char *Hilt( int row, int offset ) const;
	int Category( ) const;
	int	 mouseX	  = 320;
	int	 mouseY	  = 240;
	int	 dragging = 0;
	bool pointer  = false;

private:
	int HiltIndex( int row, int offset, bool wrap ) const;
	int primary		= 0;
	int secondary	= 0;
	int colors[ 2 ] = { 4, 4 };
	int available	= 0;
	int first[ 2 ]	= { };
};

const saberMenu_t *CurrentSaberMenuMP( int &row, bool &rejected );
} // namespace jkx
