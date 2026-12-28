// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// CG_SagaObjectiveCompleted and CG_SiegeObjectiveCompleted look up the
// goal under the winning team, then choose its audience. Round results
// always come from the viewer's own faction. Map indices are one-based.
struct objectiveAudienceMP_t {
	int	 group;
	int	 viewer;
	bool won;
};

constexpr objectiveAudienceMP_t ObjectiveAudienceMP( int winner, int viewer, int objective ) {
	return { objective ? winner : viewer, viewer, winner == viewer };
}

// CenterPrint carries a side and one signed short. Reserve the low five
// bits for objectives 1..16 (zero is round over), zero high bits for
// world activation. Neither retail client displays the event's player.
constexpr int ObjectiveNoticeMP( int objective, int slot ) {
	return objective | ( ( slot + 1 ) << 5 );
}

constexpr int NoticeObjectiveMP( int notice ) {
	return notice & 31;
}

constexpr int NoticeActivatorMP( int notice ) {
	return ( notice >> 5 ) - 1;
}

// A final triggered for the other side must not credit the activator.
constexpr int ObjectiveActivatorMP( bool final, bool sameTeam, int slot ) {
	return final && !sameTeam ? -1 : slot;
}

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
