#pragma once

namespace jkx {
// The two authored Continue buttons supply story numbers. Merely opening
// the same editor from the console must never advance a campaign.
constexpr int SaberStoryJK3SP( bool styleMenu, bool saberMenu, int allowance ) {
	return styleMenu && allowance == 1 ? 7 : saberMenu && allowance == 2 ? 13 : 0;
}

constexpr int StyleFocusJK3SP( int x, int y ) {
	if ( x >= 140 && x < 520 && y >= 125 && y < 149 ) {
		return 5;
	}
	return x >= 455 && x < 585 && y >= 444 && y < 468 ? 6 : -1;
}
}
