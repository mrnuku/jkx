// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr const char *bladeColors[] = { "red", "orange", "yellow", "green", "blue", "purple" };

// CG_AddSaberBlade picks the player's color unless a team or Siege
// class overrides it. Siege does not inherit the ordinary red/blue rule.
constexpr int SaberColorMP( int color, bool teamGame, int teamColor, bool siege, int forced = -1 ) {
	if ( teamGame && !siege && teamColor >= 0 ) {
		return teamColor;
	}
	const int selected = siege && forced >= 0 ? forced : color;
	return selected >= 0 && selected < 6 ? selected : 4;
}

constexpr int SaberPairStyleJK3MP( int first, int second ) {
	return first >= 11 ? 7 : second ? 6 : 0;
}

constexpr int ClassSaberStyleJK3MP( int mask, int current, bool cycle ) {
	if ( !mask || ( !cycle && ( mask & ( 1 << current ) ) ) ) {
		return current;
	}
	for ( int i = 0; i < 7; ++i ) {
		const int style = 1 + ( ( cycle ? current : 0 ) + i ) % 7;
		if ( mask & ( 1 << style ) ) {
			return style;
		}
	}
	return current;
}
} // namespace jkx
