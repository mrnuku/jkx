#pragma once

namespace jkx {
// CheckIntermissionExit announces the next lineup while the old scores
// are still on screen. The four-second restart is a separate decision.
constexpr bool DuelRotationDue( int rotateAfter, int now ) {
	return rotateAfter > 0 && now > rotateAfter;
}

constexpr bool FillLiveDuelMP( bool academy, bool queued, bool hasContender ) {
	// Outcast CheckTournament returns immediately on an empty arena.
	return academy ? !queued : hasContender;
}
}
