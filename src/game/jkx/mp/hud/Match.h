#pragma once

namespace jkx {
// CG_DrawOldScoreboard appends a row for a client
// outside the displayed group. Native scrolling can reach the rest.
constexpr int BoardHeightMP( int players ) {
	return players > 12 ? 15 : 25;
}

constexpr int BoardCapacityMP( int players ) {
	return players > 12 ? 19 : 12;
}

constexpr int BoardIndexMP( int row, int scroll, int capacity, int mine ) {
	if ( row == capacity ) {
		return mine >= 0 && ( mine < scroll || mine >= scroll + capacity ) ? mine : -1;
	}
	return scroll + row;
}

constexpr bool ShowBoardMP( bool held, bool review, bool alive, bool spectator, bool warmup ) {
	return held || review || ( !alive && !spectator && !warmup );
}

constexpr float WarmupScaleMP( int count ) {
	return count == 1 ? 1.25f : count == 2 ? 1.15f : count == 3 ? 1.05f : .9f;
}

constexpr int DuelOpponentMP( int slot, int first, int second ) {
	return slot == first ? second : slot == second ? first : -1;
}
}
