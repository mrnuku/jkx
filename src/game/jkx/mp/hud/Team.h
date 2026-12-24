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
}
