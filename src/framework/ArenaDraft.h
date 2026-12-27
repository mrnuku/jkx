#pragma once

namespace jkx {
// UI_DrawTeamMember numbers the non-team rows in alternating team order.
// A closed slot keeps its draft when the host lowers the player limit.
constexpr int ArenaSlot( int row, bool blue, int limit ) {
	const int slot = row >= 1 && row <= 8 ? row * 2 - ( blue ? 1 : 0 ) : 0;
	return slot <= limit ? slot : 0;
}

constexpr int ArenaBotIndex( int value, int count ) {
	return value >= 2 && value - 2 < count ? value - 2 : -1;
}

// UI_TeamMember_HandleKey skips the old None position. The host can
// always get back to Human, including when a roster has been replaced.
constexpr int CycleArenaSlot( int value, int count, bool previous ) {
	if ( count < 1 ) {
		return 1;
	}
	if ( value < 1 || value - 1 > count ) {
		value = 1;
	}
	if ( previous ) {
		return value == 1 ? count + 1 : value - 1;
	}
	return value == count + 1 ? 1 : value + 1;
}
}
