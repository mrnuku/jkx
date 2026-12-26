#pragma once

namespace jkx {
// Arena Item_TextField_HandleKey counts bytes in the original bitmap font.
// Keep one trailing NUL even when an imported field has no maxChars.
struct nameFieldMP_t {
	char value[ 64 ] = { };
	int	 cursor		 = 0;
	int	 limit		 = 0;
	bool overstrike	 = false;
	bool editing	 = false;
	bool changed	 = false;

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

	constexpr void Begin( const char *initial, int maximum ) {
		limit = maximum > 0 && maximum < int( sizeof( value ) ) ? maximum : int( sizeof( value ) ) - 1;
		int i = 0;
		while ( i < limit && initial[ i ] ) {
			value[ i ] = initial[ i ];
			++i;
		}
		value[ i ] = 0;
		cursor	   = 0;
		changed	   = false;
	}

	constexpr void Remove( bool back ) {
		if ( back ) {
			if ( cursor == 0 ) {
				return;
			}
			--cursor;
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
		value[ cursor++ ] = char( key );
		changed			  = true;
	}
};
} // namespace jkx
