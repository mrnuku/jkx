#pragma once

namespace jkx {
// Both g_saga releases let a bonus objective fire its chain without
// advancing the required count. An explicit final bypasses that count.
constexpr bool ObjectiveEndsRoundMP( int final, int completed, int required ) {
	return final == 1 || completed + ( final == -1 ? 0 : 1 ) >= required;
}

constexpr int ObjectivePointsMP( bool academy, bool sameSide, bool activator, bool ended ) {
	if ( !sameSide ) {
		return 0;
	}
	if ( !ended ) {
		return activator ? ( academy ? 20 : 3 ) : 0;
	}
	// The last goal replaces the ordinary individual award.
	return ( academy ? 10 : 5 ) + ( activator ? ( academy ? 30 : 5 ) : 0 );
}
}
