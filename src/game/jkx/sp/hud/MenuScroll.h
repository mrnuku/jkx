// Copyright (C) 2026 JKX
#pragma once

#include "../../hud/ListCapture.h"

namespace jkx {

struct menuScrollTarget_t {
	bool active;
	bool captured;
	bool hover;
};

// Menu_HandleMouseMove stops transferring focus during a capture. A
// dragged thumb can pass over another visible paragraph without taking it.
constexpr int MenuScrollTarget( const menuScrollTarget_t ( &fields )[ 2 ], bool allowUnfocused ) {
	for ( int i = 0; i < 2; ++i ) {
		if ( fields[ i ].active && fields[ i ].captured ) {
			return i;
		}
	}
	for ( int i = 0; i < 2; ++i ) {
		if ( fields[ i ].active && fields[ i ].hover ) {
			return i;
		}
	}
	if ( allowUnfocused && fields[ 0 ].active != fields[ 1 ].active ) {
		return fields[ 0 ].active ? 0 : 1;
	}
	return -1;
}

// Academy Item_TextScroll_Paint keeps a one-pixel border. The input page
// size and max offset instead use the full window, including the extra row.
struct menuScroll_t {
	int lines;
	int height;
	int lineHeight;

	constexpr int Page( ) const {
		return height / lineHeight;
	}

	constexpr int Visible( ) const {
		return ( height - 2 ) / lineHeight;
	}

	constexpr int MaxStart( ) const {
		return lines > Visible( ) ? lines - Page( ) + 1 : 0;
	}

	constexpr int Clamp( int start ) const {
		return start < 0 ? 0 : start > MaxStart( ) ? MaxStart( ) : start;
	}

	constexpr int Thumb( int start ) const {
		return MaxStart( ) > 0 ? ( height - 50 ) * Clamp( start ) / MaxStart( ) : 0;
	}

	enum hit_t {
		NO_HIT,
		UP_ARROW,
		DOWN_ARROW,
		THUMB,
		PAGE_UP,
		PAGE_DOWN
	};

	// Item_TextScroll_OverLB tests the outer edge, not the inset used
	// for painting. The raw thumb position also precedes the paint clamp.
	constexpr hit_t Hit( int start, float fromRight, int y ) const {
		if ( !MaxStart( ) || fromRight <= 0 || fromRight >= 16 || y <= 0 || y >= height ) {
			return NO_HIT;
		}
		if ( y < 16 ) {
			return UP_ARROW;
		}
		if ( y > height - 16 ) {
			return DOWN_ARROW;
		}
		const int top = 17 + Thumb( start );
		if ( y > top && y < top + 16 ) {
			return THUMB;
		}
		return y > 16 && y < top ? PAGE_UP : y > top + 16 ? PAGE_DOWN : NO_HIT;
	}

	// OpenJK's Item_TextScroll_Paint uses Raven's cursor-centered thumb
	// during capture, then leaves one pixel above the bottom arrow.
	constexpr int DrawThumb( int start, int cursorY, bool dragging ) const {
		const int top = dragging && cursorY >= 25 && cursorY <= height - 25 ? cursorY - 8 : 17 + Thumb( start );
		return top > height - 34 ? height - 34 : top;
	}
};

} // namespace jkx
