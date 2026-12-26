#pragma once
#include "../hud/MenuRect.h"
#include "../hud/MenuTransition.h"

namespace jkx {
// ui/jamp/ingame_saber.menu. List scroll position and selected hilt are
// independent: the wheel can move a selection completely out of view.
struct saberListMP_t {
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

	constexpr int Thumb( ) const {
		return top + 17 + ( MaxScroll( ) ? first * ( height - 50 ) / MaxScroll( ) : 0 );
	}

	constexpr int Drag( int y ) const {
		return Clamp( ( y - top - 25 ) * MaxScroll( ) / ( height - 50 ) );
	}

	constexpr int Index( int y ) const {
		const int row = ( y - top - 2 ) / 16;
		return y >= top && row < Rows( ) && first + row < count ? first + row : -1;
	}
};

constexpr int SaberSwatchMP( int index ) {
	constexpr int colors[] = { 4, 3, 1, 5, 2, 0 };
	return index >= 0 && index < 6 ? colors[ index ] : -1;
}

constexpr int SaberColorHitMP( int hand, int x, int y ) {
	for ( int i = 0; i < 6; ++i ) {
		if ( MenuRect( x, y, ( hand ? 375 : 120 ) + 25 * i, 237, 24, 24 ) ) {
			return i;
		}
	}
	return -1;
}

constexpr bool SaberOutsideMP( int x, int y ) {
	return !MenuRect( x, y, 105, 40, 430, 425 );
}

struct saberMenu_t {
	mutable saberTransition_t motion{ true };
	void Open( );
	void Cycle( int row, int direction );
	bool Select( int row, int index );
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
