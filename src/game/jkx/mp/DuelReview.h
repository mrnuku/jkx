// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// A slot can be reused before the next Duel state arrives. Match both
// the seat and the player generation before showing a reliable sample.
constexpr bool DuelIdentityMP( int seat, int client, int published, int current ) {
	return seat >= 0 && seat == client && published != 0 && published == current;
}

constexpr bool DuelHealthFeedJK3MP( bool academy, bool powerDuel, int setting, bool bothPlaying ) {
	return academy && !powerDuel && setting >= 1 && bothPlaying;
}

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
