#pragma once

namespace jkx {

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
};

} // namespace jkx
