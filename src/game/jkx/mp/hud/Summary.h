// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_DrawTimer leaves two units on either side of the text. The next
// element (Academy radar in team games) starts after the entire row.
constexpr float TimerBottomMP( float top, float height ) {
	return top + height + 4;
}

// CG_DrawMiniScoreboard never submits the commented 1st/2nd line.
// Academy Siege presents objectives in place of team points.
constexpr bool TeamSummaryMP( bool enabled, bool teamGame, bool siege ) {
	return enabled && teamGame && !siege;
}

constexpr bool LeaderSummaryMP( bool academy, bool hasIcon, bool enabled, bool spectator, int health ) {
	return enabled && !spectator && health > 0 && ( academy || hasIcon );
}
}
