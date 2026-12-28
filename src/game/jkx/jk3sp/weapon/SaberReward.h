// Copyright (C) 2026 JKX
#pragma once
#include "../../hud/MenuRect.h"

namespace jkx {
// The two authored Continue buttons supply story numbers. Merely opening
// the same editor from the console must never advance a campaign.
constexpr int SaberStoryJK3SP( bool styleMenu, bool saberMenu, int allowance ) {
	return styleMenu && allowance == 1 ? 7 : saberMenu && allowance == 2 ? 13 : 0;
}

constexpr int StyleFocusJK3SP( int x, int y ) {
	if ( MenuRect( x, y, 140, 125, 380, 24 ) ) {
		return 5;
	}
	return MenuRect( x, y, 455, 444, 130, 24 ) ? 6 : -1;
}
}
