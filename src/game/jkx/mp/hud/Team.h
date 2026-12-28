// Copyright (C) 2026 JKX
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

// RestoreEquipmentMP accepts timers only for the matching player life.
// Outside the PVS a living team report can still use those deadlines,
// but never trust stale inventory flag bits.
constexpr int TeamPowerMaskMP( int snapshot, bool current, bool flags, bool red, bool blue,
							   bool reportedAlive = false ) {
	const int items = current ? snapshot : reportedAlive ? ( snapshot & ~3 ) : 0;
	return flags ? ( items & ~3 ) | ( red ? 1 : 0 ) | ( blue ? 2 : 0 ) : items;
}
}
