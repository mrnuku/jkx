#pragma once

namespace jkx {

constexpr float HudBorderMP( int pixels, int virtualExtent ) {
	return float( pixels ) / virtualExtent;
}

constexpr bool ServerTokenStopMP( char c ) {
	return c == 0 || c == ' ' || c == ':' || c == '.' || c == '\n';
}

// CG_DrawCenterString clips each physical line and then skips to its
// newline. Avoid leaving an incomplete UTF-8 glyph on that last column.
constexpr int CenterLineBytesMP( const char *line ) {
	int n = 0;
	while ( n < 50 && line[ n ] && line[ n ] != '\n' ) {
		++n;
	}
	while ( n && ( line[ n ] & 0xc0 ) == 0x80 ) {
		--n;
	}
	return n;
}

constexpr int CenterTopMP( int y, int lines ) {
	return y - lines * 16 / 2;
}

constexpr int HudColorMP( char code ) {
	return code >= '0' && code <= '9' ? ( code - '0' ) & 7 : -1;
}

}
