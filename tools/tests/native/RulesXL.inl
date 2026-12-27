#include "src/game/jkx/mp/hud/Rules.h"

constexpr bool RulesScrollXL( ) {
	jkx::rulesMP_t rules;
	rules.height	 = 225;
	rules.lineHeight = 15;
	rules.count		 = 22;
	if ( rules.Rows( ) != 15 || rules.Limit( ) != 8 || rules.Thumb( ) != 17 ) {
		return false;
	}
	rules.Press( 200, false, 1 );
	if ( rules.first != 8 || rules.DrawThumb( 0 ) != 191 || rules.captured ) {
		return false;
	}
	rules.Press( 3, false, 2 );
	if ( !rules.captured || rules.first != 7 || rules.capture.Repeat( 502 ) || !rules.capture.Repeat( 503 ) ) {
		return false;
	}
	rules.Press( rules.Thumb( ) + 1, true, 510 );
	if ( !rules.captured || rules.capture.step || rules.DrawThumb( 100 ) != 92 ) {
		return false;
	}
	rules.capture.Drag( 25, rules.height, rules.Limit( ), rules.first );
	return !rules.first;
}

constexpr bool RulesWrapXL( ) {
	const char				  text[]  = "A BC:D";
	int						  cursor  = 0;
	const jkx::scrollLineMP_t oldLine = jkx::ScrollLineJK2MP( text, cursor, 5, []( int, int &at, unsigned int & ) {
		++at;
		return 1.f;
	} );
	if ( oldLine.end != 1 || cursor != 2 ) {
		return false;
	}
	cursor = 0;
	const jkx::scrollLineMP_t newLine =
		jkx::ScrollLineJK3MP( text, cursor, false, 6, [ &text ]( int, int &at, unsigned int &ch ) {
			ch = text[ at++ ];
			return float( at );
		} );
	return newLine.end == 5 && cursor == 5;
}

static_assert( RulesScrollXL( ) && RulesWrapXL( ) );
