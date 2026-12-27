#include "src/game/jkx/jk3mp/hud/SiegeMenu.h"

static_assert( jkx::SiegeScrollClickJK3MP( 611, 358, 390 ).delta == 0 );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 358, 390 ).delta == -1 );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 372, 390 ).delta == 0 );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 373, 390 ).delta == -6 );
static_assert( !jkx::SiegeScrollClickJK3MP( 626, 390, 390 ).drag );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 391, 390 ).drag );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 406, 390 ).delta == 0 );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 424, 390 ).delta == 6 );
static_assert( jkx::SiegeScrollClickJK3MP( 626, 426, 390 ).delta == 1 );

constexpr bool SiegeWrapXL( const char *text, int limit, int first, int end, int next, bool unspaced = false ) {
	int					   cursor = 0;
	const jkx::siegeLine_t line =
		jkx::SiegeLineJK3MP( text, cursor, unspaced, [ text, limit ]( int start, int &at, unsigned int &ch ) {
			ch = text[ at ] == '#' ? 0x3002 : text[ at ];
			++at;
			while ( ( text[ at ] & 0xc0 ) == 0x80 ) {
				++at;
			}
			return at - start >= limit ? 274.f : 273.f;
		} );
	return line.start == first && line.end == end && cursor == next;
}

static_assert( SiegeWrapXL( "  ab:cd", 5, 2, 5, 5 ) );
static_assert( SiegeWrapXL( "a bcde", 5, 0, 2, 2 ) );
static_assert( SiegeWrapXL( "abcdef", 5, 0, 4, 4 ) );
static_assert( SiegeWrapXL( "\r\nx", 5, 0, 0, 2 ) );
static_assert( SiegeWrapXL( "a\xc3\xa9", 3, 0, 1, 1 ) );
static_assert( SiegeWrapXL( "\xc3\xa9", 1, 0, 2, 2 ) );
static_assert( SiegeWrapXL( "a#b", 2, 0, 2, 2, true ) );
