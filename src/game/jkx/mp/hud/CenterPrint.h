// Copyright (C) 2026 JKX
#pragma once

#include "../../common/hud/CenterText.h"

namespace jkx {

constexpr float HudBorderMP( int pixels, int virtualExtent ) {
	return float( pixels ) / virtualExtent;
}

constexpr const char *TokenSectionMP( bool academy, bool server ) {
	return server ? ( academy ? "MP_SVGAME" : "SVINGAME" ) : ( academy ? "MP_INGAME" : "INGAMETEXT" );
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

// OpenJK Academy BugFix19 estimates the height before doing word
// breaks. Its column counter continues across authored newlines.
constexpr int CenterLineCountMP( const char *text, bool academy ) {
	int lines  = 1;
	int column = 0;
	while ( *text ) {
		if ( academy && ++column == 50 ) {
			++lines;
			column = 0;
		} else if ( *text == '\n' ) {
			++lines;
		}
		++text;
	}
	return lines;
}

struct centerLineMP_t {
	int length;
	int advance;
};

constexpr centerLineMP_t CenterLineMP( const char *line, bool academy ) {
	const int length = CenterLineBytesMP( line );
	int		  next	 = length;
	if ( !academy ) {
		// Outcast skips the clipped remainder up to the next physical line.
		while ( line[ next ] && line[ next ] != '\n' ) {
			++next;
		}
	} else if ( length && line[ length ] && line[ length ] != '\n' && line[ length ] != ' ' &&
				line[ length - 1 ] != ' ' ) {
		for ( int i = length - 2; i >= 0; --i ) {
			if ( line[ i ] == ' ' ) {
				return { i, i + 1 };
			}
		}
	}
	return { length, next + ( line[ next ] == '\n' ? 1 : 0 ) };
}

constexpr bool DuelStartNoticeMP( int previous, int opponent, int until, int nextUntil ) {
	return previous && previous == opponent && until && !nextUntil;
}

constexpr int CenterTopMP( int y, int lines ) {
	return y - lines * 16 / 2;
}

constexpr int HudColorMP( char code ) {
	return code >= '0' && code <= '9' ? ( code - '0' ) & 7 : -1;
}

}
