#pragma once

namespace jkx {
// Match the visible controls in DrawCampaignSabers. The gap between
// swatches must never change a colour or activate the last focused row.
constexpr int SaberFocusJK3( int x, int y, int upgrade, int type, int alternate ) {
	if ( upgrade == 2 && x >= 32 && x < 192 && y >= 132 && y < 192 ) {
		return 0;
	}
	for ( int i = 0; i < ( type == 1 ? 2 : 1 ); ++i ) {
		if ( x >= 210 && x < 420 && y >= 130 + i * 20 && y < 150 + i * 20 ) {
			return 1 + i;
		}
		const int top = i ? 170 : 124;
		if ( x >= 446 && x < 446 + 34 * 5 && ( x - 446 ) % 34 < 24 && y >= top && y < top + 24 ) {
			return 3 + i;
		}
	}
	if ( !type && alternate && x >= 240 && x < 620 && y >= 190 && y < 214 ) {
		return 5;
	}
	return x >= 455 && x < 585 && y >= 444 && y < 468 ? 6 : -1;
}

// Item_SetFocus skips hidden and disabled buttons in either direction.
constexpr int CampaignFocus( int cursor, int direction, int count, unsigned int enabled ) {
	for ( int i = 0; i < count; ++i ) {
		cursor = ( cursor + direction + count ) % count;
		if ( enabled & ( 1u << cursor ) ) {
			return cursor;
		}
	}
	return -1;
}

constexpr int DatapadTab( bool academy, int page, int step ) {
	// Academy puts Force before Moves. Outcast uses Inventory before Force.
	const int order[] = { 0, 1, 3, 2 };
	return academy ? order[ ( order[ page ] + step + 4 ) % 4 ] : ( page + step + 4 ) % 4;
}

constexpr bool PowerFocusJK3( int row, int pending, int level ) {
	return row == 9 || ( row == 8 ? pending >= 0 : pending < 0 ? level < 3 : row == pending );
}

// ingamemissionselect1..3 use the same fadeCycle, fadeAmount and
// transition2 intervals. Sample elapsed game time so saves retain the phase.
constexpr float MissionStepJK3( int elapsed, int interval, int steps ) {
	return elapsed <= 0 ? 0 : elapsed >= interval * steps ? 1 : float( elapsed / interval ) / steps;
}
}
