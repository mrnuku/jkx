#pragma once

namespace jkx {
constexpr int overlayRowsMP = 8;

constexpr bool ShowTeamOverlayMP( int setting, bool spectator, bool validTeam ) {
	return setting == 1 && !spectator && validTeam;
}

constexpr int TeamColumnLimitMP( bool academy, bool location ) {
	return location ? ( academy ? 64 : 16 ) : ( academy ? 32 : 12 );
}

constexpr int TeamOverlayColumnsMP( int names, int locations ) {
	return names + locations + 4 + 7;
}

// Timed pickups require a current player snapshot. The CTF game state
// independently reports both flag carriers, even outside the viewer's PVS.
constexpr int TeamPowerMaskMP( int snapshot, bool current, bool flags, bool red, bool blue ) {
	const int items = current ? snapshot : 0;
	return flags ? ( items & ~3 ) | ( red ? 1 : 0 ) | ( blue ? 2 : 0 ) : items;
}
}
