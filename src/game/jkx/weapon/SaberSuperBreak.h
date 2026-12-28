// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// PM_PowerLevelForSaberAnim and G_PowerLevelForSaberAnim use the same
// damage windows in both Academy modes. Negative means a different pose.
struct superBreakWindow_t {
	const char *clip;
	int			elapsed;
	int			remaining;
	bool		primaryOnly;
};

inline constexpr superBreakWindow_t superBreakWindows[] = {
	{ "BOTH_LK_S_DL_T_SB_1_W", 0, 700, false },
	{ "BOTH_LK_S_ST_S_SB_1_W", 0, 300, false },
	{ "BOTH_LK_S_DL_S_SB_1_W", 400, 700, false },
	{ "BOTH_LK_S_S_S_SB_1_W", 400, 700, false },
	{ "BOTH_LK_S_ST_T_SB_1_W", 400, 150, false },
	{ "BOTH_LK_S_S_T_SB_1_W", 400, 150, false },
	{ "BOTH_LK_DL_DL_T_SB_1_W", 0, 0, false },
	{ "BOTH_LK_DL_DL_S_SB_1_W", 1000, 0, false },
	{ "BOTH_LK_DL_ST_S_SB_1_W", 1000, 0, false },
	{ "BOTH_LK_DL_ST_T_SB_1_W", 650, 950, false },
	// Only the right hand strikes the single-saber opponent.
	{ "BOTH_LK_DL_S_S_SB_1_W", 450, 900, true },
	{ "BOTH_LK_DL_S_T_SB_1_W", 150, 250, true },
	{ "BOTH_LK_ST_DL_S_SB_1_W", 0, 0, false },
	// The staff's top win against dual blades is a kick.
	{ "BOTH_LK_ST_DL_T_SB_1_W", -1, 0, false },
	{ "BOTH_LK_ST_ST_S_SB_1_W", 350, 800, false },
	{ "BOTH_LK_ST_S_S_SB_1_W", 350, 800, false },
	{ "BOTH_LK_ST_ST_T_SB_1_W", 0, 0, false },
	{ "BOTH_LK_ST_S_T_SB_1_W", 0, 0, false },
};

constexpr const superBreakWindow_t *SaberSuperBreakWindowJK3( const char *clip ) {
	if ( !clip || clip[ 0 ] != 'B' || clip[ 1 ] != 'O' || clip[ 2 ] != 'T' || clip[ 3 ] != 'H' || clip[ 4 ] != '_' ||
		 clip[ 5 ] != 'L' || clip[ 6 ] != 'K' ) {
		return nullptr;
	}
	for ( const superBreakWindow_t &window : superBreakWindows ) {
		int i = 7;
		while ( clip[ i ] && clip[ i ] == window.clip[ i ] ) {
			++i;
		}
		if ( !clip[ i ] && !window.clip[ i ] ) {
			return &window;
		}
	}
	return nullptr;
}

constexpr int SaberSuperBreakPowerJK3( const char *clip, int elapsed, int remaining, int blade ) {
	const superBreakWindow_t *window = SaberSuperBreakWindowJK3( clip );
	if ( !window ) {
		return -1;
	}
	return window->elapsed >= 0 && elapsed >= window->elapsed && remaining >= window->remaining &&
				   ( !window->primaryOnly || blade < 8 )
			   ? 5
			   : 0;
}

// Both SP break paths activate the trail, except for the staff kick.
constexpr bool SaberSuperBreakTrailJK3SP( const char *clip ) {
	const superBreakWindow_t *window = SaberSuperBreakWindowJK3( clip );
	return window && window->elapsed >= 0;
}

}
