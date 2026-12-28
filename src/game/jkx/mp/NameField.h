// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Arena Item_TextField_HandleKey counts bytes in the original bitmap font.
// Keep one trailing NUL even when an imported field has no maxChars.
struct nameFieldMP_t {
	char value[ 64 ]   = { };
	int	 cursor		   = 0;
	int	 limit		   = 0;
	int	 paintOffset   = 0;
	int	 maxPaintChars = 0;
	bool overstrike	   = false;
	bool editing	   = false;
	bool changed	   = false;

	constexpr bool PublishOnClose( bool userClose ) const {
		return userClose && changed && value[ 0 ] != 0;
	}

	constexpr int Length( ) const {
		int n = 0;
		while ( value[ n ] ) {
			++n;
		}
		return n;
	}

	constexpr void Begin( const char *initial, int maximum, int visible = 0 ) {
		limit		  = maximum > 0 && maximum < int( sizeof( value ) ) ? maximum : int( sizeof( value ) ) - 1;
		maxPaintChars = visible > 0 && visible < limit ? visible : limit;
		paintOffset	  = 0;
		int i		  = 0;
		while ( i < limit && initial[ i ] ) {
			value[ i ] = initial[ i ];
			++i;
		}
		value[ i ] = 0;
		cursor	   = 0;
		changed	   = false;
	}

	constexpr void MoveCursor( int position ) {
		const int length = Length( );
		cursor			 = position < 0 ? 0 : position > length ? length : position;
		if ( cursor < paintOffset ) {
			paintOffset = cursor;
		} else if ( cursor > paintOffset + maxPaintChars ) {
			paintOffset = cursor - maxPaintChars;
		}
	}

	constexpr void StartEdit( bool academy ) {
		MoveCursor( 0 );
		editing = true;
		// Outcast forces overstrike on both Enter and mouse activation.
		// OpenJK's Academy UI instead keeps the current Insert mode.
		if ( !academy ) {
			overstrike = true;
		}
	}

	constexpr bool FinishEdit( bool academy, bool acceptOrEscape, bool primaryOutside ) {
		// OpenJK treats a primary click outside the field like Enter.
		// Consume that click before the newly pointed button can run.
		const bool consumed = acceptOrEscape || ( academy && primaryOutside );
		if ( academy && consumed ) {
			overstrike = false;
		}
		paintOffset = 0;
		editing		= false;
		return consumed;
	}

	constexpr void Remove( bool back ) {
		if ( back ) {
			if ( cursor == 0 ) {
				return;
			}
			MoveCursor( cursor - 1 );
		}
		if ( !value[ cursor ] ) {
			return;
		}
		for ( int i = cursor; value[ i ]; ++i ) {
			value[ i ] = value[ i + 1 ];
		}
		changed = true;
	}

	constexpr void Type( int key ) {
		if ( key == 8 ) {
			Remove( true );
			return;
		}
		// Native userinfo uses backslashes as separators. Never turn a
		// character from the input stream into console command text.
		if ( key < 32 || key > 255 || key == 127 || key == '\\' || key == '"' || key == ';' || cursor >= limit ) {
			return;
		}
		const int len = Length( );
		if ( !overstrike ) {
			if ( len >= limit ) {
				return;
			}
			for ( int i = len; i >= cursor; --i ) {
				value[ i + 1 ] = value[ i ];
			}
		} else if ( cursor == len ) {
			value[ cursor + 1 ] = 0;
		}
		value[ cursor ] = char( key );
		MoveCursor( cursor + 1 );
		changed = true;
	}

	// OpenJK added Ctrl-V to Academy's UI. Feed printable clipboard
	// characters through the same insert, overstrike and userinfo checks.
	// Control bytes in the clipboard must never act as editing commands.
	constexpr void Paste( bool academy, int key ) {
		if ( academy && editing && key >= 32 && key != 127 ) {
			Type( key );
		}
	}
};
} // namespace jkx
