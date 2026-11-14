// Copyright (C) 2026 openQ4 contributors.
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <limits>

#define ID_INLINE inline
#define BIT( bit ) ( 1u << ( bit ) )
#define id_attribute( attributes )
using byte	= unsigned char;
using dword = std::uint32_t;
class idCmdArgs;
class idVec2;
class idVec3;
class idVec4;
#include "src/idlib/math/Math.h"

class idLib {
public:
	[[noreturn]] static void Error( const char *, ... ) {
		std::abort( );
	}

	static int SizeToInt( size_t value, const char * ) {
		assert( value <= static_cast<size_t>( std::numeric_limits<int>::max( ) ) );
		return static_cast<int>( value );
	}
};

#include "src/idlib/containers/List.h"
#include "src/idlib/Str.h"
#include "SubtitlePagingStringsUnderTest.inc"
#include "src/game/gamesys/SubtitlePaging.h"
using namespace OpenQ4Subtitles;
static int Glyph(const char* p, int n, float& width) {
	width = 1;
	return static_cast<unsigned char>(*p) >= 0xc0 && n > 1 ? 2 : 1;
}
int main() {
	assert(CanvasBottom(16.0f/9, false) == 570 && CanvasBottom(16.0f/9, true) == 640);
	for (float aspect : {4.0f/3, 9.0f/16}) {
		const float bottom = CanvasBottom(aspect, true);
		assert(bottom < 360 + 202.5f * aspect && bottom > 360);
		assert(bottom - (12 + 2 * 34 * 1.4f * 2) > 360 - 202.5f * aspect);
	}
	// Portrait cinematics: when two lines fit under the artwork, the panel hangs
	// 12 below it, clear of every title row Awakening's intro draws in the
	// picture (GUI y 270-310) and in its lower band (GUI y 430-470). When only
	// one fits, a one-line panel (a lone caption paged a line at a time) does too.
	for (float aspect : {9.0f/16, 10.0f/16, 3.0f/4, 0.9f}) {
		const float artworkTop = 360 - 270 * aspect, artworkBottom = 360 + 270 * aspect;
		for (float pitch : {17 * 1.4f, 17 * 1.6f * 1.4f, 17 * 2 * 1.4f, 17 * 2 * 2 * 1.4f}) {
			const int fit = artworkBottom + 24 + 2 * pitch <= 708 ? 2 : artworkBottom + 24 + pitch <= 708 ? 1 : 0;
			assert(LinesBelowArtwork(aspect, pitch) == fit);
			for (int lines : {1, 2}) {
				const float bottom = CanvasBottom(aspect, true, pitch, lines);
				const float top = bottom - (12 + pitch * lines);
				if (fit == 2 || (fit == 1 && lines == 1)) {
					assert(std::fabs(top - (artworkBottom + 12)) < 0.01f && bottom <= 708.01f);
					for (float y : {270.0f, 310.0f, 430.0f, 470.0f})
						assert(artworkTop + (artworkBottom - artworkTop) * y / 480 < top);
				} else {
					assert(bottom == CanvasBottom(aspect, true)); // too tall below: stays in the picture
				}
			}
		}
	}
	assert(CanvasBottom(9.0f/16, true, 17 * 1.4f, 2) <= 708 && CanvasBottom(9.0f/16, true, 17 * 2 * 2 * 1.4f, 2) == CanvasBottom(9.0f/16, true));
	// Two speakers where one line fits below: the second panel sits 12 above the artwork,
	// on screen, in room equal to the room below.
	for (float aspect : {9.0f/16, 3.0f/4}) {
		const float pitch = 17 * 2 * 2 * 1.4f, artworkTop = 360 - 270 * aspect, artworkBottom = 360 + 270 * aspect;
		const float above = CanvasAboveBottom(aspect);
		assert(std::fabs(above - (artworkTop - 12)) < 0.01f && above - (12 + pitch) >= 12);
		assert(std::fabs((above - 24) - (708 - artworkBottom - 24)) < 0.01f); // text room: margin and padding each side
	}
	// A speaker label indents the words by its whole width, or is left out past half the line.
	assert(SpeakerIndent(100, 340) == 100 && SpeakerIndent(170, 340) == 170 && SpeakerIndent(171, 340) == 0);
	assert(SpeakerIndent(0, 340) == 0 && SpeakerIndent(std::numeric_limits<float>::quiet_NaN(), 340) == 0 &&
	       SpeakerIndent(100, std::numeric_limits<float>::infinity()) == 0);
	// The largest text (both scales at 2) at 9:16 and 3:4 fits one line below the picture, not two.
	assert(LinesBelowArtwork(9.0f/16, 17 * 2 * 2 * 1.4f) == 1 && LinesBelowArtwork(3.0f/4, 17 * 2 * 2 * 1.4f) == 1);
	assert(CanvasBottom(9.0f/16, true, 17 * 2 * 2 * 1.4f, 1) <= 708 && CanvasBottom(9.0f/16, true, 17 * 2 * 2 * 1.4f, 1) > 360 + 270 * 9.0f/16);
	assert(LinesBelowArtwork(4.0f/3, 17 * 1.4f) == 0 && LinesBelowArtwork(16.0f/9, 17 * 1.4f) == 0);
	assert(LinesBelowArtwork(9.0f/16, std::numeric_limits<float>::quiet_NaN()) == 0 && LinesBelowArtwork(9.0f/16, -5) == 0);
	// 4:3 and wider, gameplay, and an unusable pitch keep the earlier placement.
	assert(CanvasBottom(4.0f/3, true, 17 * 1.4f, 2) == CanvasBottom(4.0f/3, true));
	assert(CanvasBottom(16.0f/9, true, 17 * 1.4f, 2) == 640 && CanvasBottom(9.0f/16, false, 17 * 1.4f, 2) == 570);
	assert(CanvasBottom(9.0f/16, true, std::numeric_limits<float>::quiet_NaN(), 2) == CanvasBottom(9.0f/16, true));
	assert(CanvasBottom(9.0f/16, true, -5, 2) == CanvasBottom(9.0f/16, true));
	assert(CanvasBottom(std::numeric_limits<float>::quiet_NaN(), true, 17 * 1.4f, 2) == 640);
	idList<Page> pages;
	Paginate( "one two three four five six", 7, 2, Glyph, pages );
	assert( pages.Num( ) == 3 && pages[ 0 ].lines[ 0 ] == "one two" && pages[ 0 ].lines[ 1 ] == "three" );
	assert( pages[ 1 ].lines[ 0 ] == "four" && pages[ 1 ].lines[ 1 ] == "five" );
	assert( PageAt( pages, -5, 1000 ) == 0 && PageAt( pages, 1000, 1000 ) == 2 );
	int last = 0;
	for ( int time = 0; time < 1000; ++time ) {
		const int at = PageAt( pages, time, 1000 );
		assert( at >= last );
		last = at;
	}
	assert( PageAt( pages, 5, 0 ) == -1 );
	Paginate( " \n\t\r ", 8, 2, Glyph, pages );
	assert( pages.Num( ) == 0 && PageAt( pages, 5, 100 ) == -1 );
	Paginate( "text", 0, 1, Glyph, pages );
	assert( pages.Num( ) == 0 );
	Paginate( "text", std::numeric_limits<float>::quiet_NaN( ), 1, Glyph, pages );
	assert( pages.Num( ) == 0 );
	Paginate( "text", std::numeric_limits<float>::infinity( ), 1, Glyph, pages );
	assert( pages.Num( ) == 0 );
	Paginate( "abc\ndef\r\nghi", 20, 2, Glyph, pages );
	assert( pages.Num( ) == 2 && pages[ 0 ].lines[ 1 ] == "def" && pages[ 1 ].lines[ 0 ] == "ghi" );
	Paginate( "abcdefghijk", 3, 1, Glyph, pages );
	assert( pages.Num( ) == 4 && pages[ 0 ].lines[ 0 ] == "abc" && pages[ 3 ].lines[ 0 ] == "jk" );
	Paginate( "\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9", 2, 1, Glyph, pages );
	assert( pages.Num( ) == 3 && pages[ 0 ].lines[ 0 ].Length( ) == 4 && pages[ 2 ].lines[ 0 ].Length( ) == 2 );
	// Even an oversized glyph makes progress.
	Paginate( "abc", 0.1f, 2, Glyph, pages );
	assert( pages.Num( ) == 2 && pages[ 0 ].lines[ 0 ] == "a" && pages[ 0 ].lines[ 1 ] == "b" );

	// The input need not be terminated within the hard byte limit.
	char oversized[ 4096 ];
	memset( oversized, 'x', sizeof( oversized ) );
	Paginate( oversized, 80, 2, Glyph, pages );
	assert( pages.Num( ) > 0 && pages.Num( ) < 256 && pages[ pages.Num( ) - 1 ].end == 4096 );
	assert( PageAt( pages, std::numeric_limits<int>::max( ), std::numeric_limits<int>::max( ) ) == pages.Num( ) - 1 );
	Paginate( oversized, 1, 1, Glyph, pages );
	assert( pages.Num( ) == 256 && pages[ 255 ].end == 256 );
	Paginate(
		"abcdef", 2, 1,
		[]( const char *, int, float &advance ) {
			advance = 1.0f;
			return 0;
		},
		pages );
	assert( pages.Num( ) == 3 ); // Malformed input cannot stall pagination.
	std::puts( "Subtitle pagination: wrapping, timing, overlap rows, UTF-8, bounds and cinematic placement passed" );
}
