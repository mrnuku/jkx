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

	// OpenJK's Item_TextScroll_Paint uses Raven's cursor-centered thumb
	// during capture, then leaves one pixel above the bottom arrow.
	constexpr int DrawThumb( int start, int cursorY, bool dragging ) const {
		const int top = dragging && cursorY >= 25 && cursorY <= height - 25 ? cursorY - 8 : 17 + Thumb( start );
		return top > height - 34 ? height - 34 : top;
	}
};

} // namespace jkx
