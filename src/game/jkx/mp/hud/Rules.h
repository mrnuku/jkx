// Copyright (C) 2026 JKX
#pragma once

#include "../../hud/ListCapture.h"
#include "../../hud/MenuRect.h"

class idDict;

namespace jkx {

struct scrollLineMP_t {
	int start;
	int end;
};

// Item_TextScroll_BuildLines measures through the current character before
// accepting a break. Keep punctuation with its word, including hanging
// punctuation in languages that allow breaks between individual characters.
template<class Measure>
constexpr scrollLineMP_t ScrollLineJK3MP( const char *text, int &cursor, bool unspaced, int limit, Measure measure ) {
	while ( text[ cursor ] == ' ' ) {
		++cursor;
	}
	const int start = cursor;
	int		  best	= start;
	while ( text[ cursor ] ) {
		const int before = cursor;
		if ( text[ cursor ] == '\n' || text[ cursor ] == '\r' ) {
			if ( text[ cursor++ ] == '\r' && text[ cursor ] == '\n' ) {
				++cursor;
			}
			return { start, before };
		}
		unsigned int ch		 = 0;
		const float	 width	 = measure( start, cursor, ch );
		const bool	 hanging = unspaced && ( ch == 0x3001 || ch == 0x3002 || ch == 0xff0c || ch == 0xff0e ||
											 ch == 0xff01 || ch == 0xff1f || ch == 0xff1a || ch == 0xff1b );
		if ( width >= limit && !hanging ) {
			// A single oversized glyph must still advance, without cutting its UTF-8 bytes.
			cursor = best > start ? best : before > start ? before : cursor;
			break;
		}
		if ( ch == ' ' || ch == '!' || ch == '?' || ch == ',' || ch == '.' || ch == ';' || ch == ':' ||
			 ( unspaced && ch > 255 ) ) {
			best = cursor;
		}
	}
	return { start, cursor };
}

// Outcast builds lines by accumulating character advances, then backs up
// to whitespace only after crossing the edge. For a word wider than the
// entire viewport retain whole characters instead of dropping its first byte.
template<class Measure>
constexpr scrollLineMP_t ScrollLineJK2MP( const char *text, int &cursor, int limit, Measure measure ) {
	const int start		= cursor;
	int		  lastSpace = -1;
	float	  width		= 0;
	while ( text[ cursor ] ) {
		const int before = cursor;
		if ( text[ cursor ] == '\n' || text[ cursor ] == '\r' ) {
			if ( text[ cursor++ ] == '\r' && text[ cursor ] == '\n' ) {
				++cursor;
			}
			return { start, before };
		}
		if ( text[ cursor ] == ' ' || text[ cursor ] == '\t' ) {
			lastSpace = before;
		}
		unsigned int ch = 0;
		width += measure( before, cursor, ch );
		if ( width > limit ) {
			if ( lastSpace >= start ) {
				cursor = lastSpace;
				while ( text[ cursor ] == ' ' || text[ cursor ] == '\t' ) {
					++cursor;
				}
				return { start, lastSpace };
			}
			if ( before > start ) {
				cursor = before;
			}
			break;
		}
	}
	return { start, cursor };
}

struct rulesMP_t {
	const idDict  *page		  = nullptr;
	int			   section	  = 0;
	int			   selected	  = -1;
	int			   focus	  = -1;
	int			   move		  = -1;
	int			   lastClick  = -1;
	int			   first	  = 0;
	int			   count	  = 0;
	int			   height	  = 0;
	int			   lineHeight = 0;
	scrollLineMP_t lines[ 256 ];
	listCapture_t  capture;
	bool		   captured = false;

	const char *ViewPrefix( ) const;
	const char *DescriptionPrefix( ) const;

	constexpr bool EscapeCue( bool academy, bool button ) const {
		return academy && ( button || section == 0 || section == 5 );
	}

	// Force and Weapons declare each text field just after its button.
	// Games and Items put the group of text fields after all the buttons.
	// Only the visible field participates in Menu_SetNextCursorItem.
	constexpr int StepFocus( int buttons, bool back, bool view, bool reverse ) const {
		int		   order[ 18 ] = { };
		int		   n		   = 0;
		const bool backFirst   = back && section > 0 && section < 5;
		const bool inlineView  = view && ( section == 2 || section == 3 );
		if ( buttons <= 0 || buttons > 16 ) {
			return -1;
		}
		if ( backFirst ) {
			order[ n++ ] = buttons;
		}
		for ( int i = 0; i < buttons; ++i ) {
			order[ n++ ] = i;
			if ( inlineView && selected == i ) {
				order[ n++ ] = buttons + 1;
			}
		}
		if ( view && !inlineView ) {
			order[ n++ ] = buttons + 1;
		}
		if ( back && !backFirst ) {
			order[ n++ ] = buttons;
		}
		for ( int i = 0; i < n; ++i ) {
			if ( order[ i ] == focus ) {
				return order[ ( i + n + ( reverse ? -1 : 1 ) ) % n ];
			}
		}
		return order[ reverse ? n - 1 : 0 ];
	}

	constexpr int Rows( ) const {
		return lineHeight > 0 ? height / lineHeight : 0;
	}

	constexpr int Limit( ) const {
		return Rows( ) && count >= Rows( ) ? count - Rows( ) + 1 : 0;
	}

	constexpr void Scroll( int position ) {
		first = position < 0 ? 0 : position > Limit( ) ? Limit( ) : position;
	}

	constexpr int Thumb( ) const {
		return 17 + ( Limit( ) ? first * ( height - 50 ) / Limit( ) : 0 );
	}

	constexpr int DrawThumb( int y ) const {
		const int top = captured && y >= 25 && y <= height - 25 ? y - 8 : Thumb( );
		return top > height - 34 ? height - 34 : top;
	}

	constexpr void Press( int y, bool middle, unsigned now ) {
		const int thumb = Thumb( );
		const int arrow = y < 16 ? -1 : y > height - 16 ? 1 : 0;
		captured		= ( !middle && arrow ) || ( y > thumb && y < thumb + 16 );
		if ( captured ) {
			capture.Begin( arrow, y, now );
		}
		if ( !middle ) {
			Scroll( first + ( arrow ? arrow : y > 16 && y < thumb ? -Rows( ) : y > thumb + 16 ? Rows( ) : 0 ) );
		}
	}
};

} // namespace jkx
