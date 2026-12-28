// Copyright (C) 2026 JKX
#pragma once
#include "../../gamesys/ViewOverlay.h"

namespace jkx {
enum class boardTitleMP_t {
	DEFAULT,
	WINNER,
	ROSTER,
	KILLER,
	BLANK
};

// CG_DrawOldScoreboard reserves the duel result line for intermission.
// The released Academy client deliberately paints a blank killer line.
constexpr boardTitleMP_t BoardTitleMP( bool academy, bool review, bool winner, bool roster, bool killed ) {
	if ( review && winner ) {
		return boardTitleMP_t::WINNER;
	}
	if ( review && roster ) {
		return boardTitleMP_t::ROSTER;
	}
	if ( killed ) {
		return academy ? boardTitleMP_t::BLANK : boardTitleMP_t::KILLER;
	}
	return boardTitleMP_t::DEFAULT;
}

// CG_DrawOldScoreboard appends a row for a client
// outside the displayed group. Native scrolling can reach the rest.
constexpr int BoardHeightMP( int players ) {
	return players > 12 ? 15 : 25;
}

constexpr int BoardCapacityMP( int players ) {
	return players > 12 ? 19 : 12;
}

// CalculateRanks marks the entire run of equal scores. The score command
// also lists spectators and connecting clients, who cannot create a tie.
constexpr bool BoardSharesRankMP( int score, int other, bool spectator, int ping ) {
	return !spectator && ping >= 0 && score == other;
}

// CG_GetTeamCount caps each team before reserving room for the losing
// team's highest scorers. Keep the rest accessible by native scrolling.
constexpr int BoardLeadingRowsMP( int first, int second, int capacity ) {
	first  = first < capacity ? first : capacity;
	second = second < capacity ? second : capacity;
	if ( first > 10 && first + second > capacity ) {
		return first - second > 10 ? first - second : 10;
	}
	return first;
}

constexpr bool ShowDuelHealthJK3MP( int setting, bool spectator, bool duel, bool powerDuel, bool current ) {
	return duel && !powerDuel && current && setting >= ( spectator ? 1 : 2 );
}

constexpr float DuelHealthRatioJK3MP( int health ) {
	return health > 100 ? 1.f : health < 0 ? 0.f : health / 100.f;
}

constexpr int BoardIndexMP( int row, int scroll, int capacity, int mine ) {
	if ( row == capacity ) {
		return mine >= 0 && ( mine < scroll || mine >= scroll + capacity ) ? mine : -1;
	}
	return scroll + row;
}

// CG_DrawOldScoreboard puts an undisplayed local row below the last
// team. Keep that break even if scrolling ended on the local team.
constexpr bool BoardBreakMP( int row, int capacity, int previous, int group ) {
	return row > 0 && ( row == capacity || previous != group );
}

// CG_NewClientInfo requires a resolved class for the scoreboard marker.
// A class-less request must not silently display the first reinforcement kit.
constexpr int BoardClassSlotJK3MP( int approved, int requested, bool current ) {
	return current && approved > 0 ? approved : requested;
}

constexpr bool ShowBoardMP( bool held, bool review, bool alive, bool spectator, bool warmup ) {
	return held || review || ( !alive && !spectator && !warmup );
}

struct scoreDisplayMP_t {
	bool held		   = false;
	bool visible	   = false;
	int	 scoreFadeTime = 0;

	constexpr void Update( int now, bool enabled, bool scores, bool review, bool alive, bool spectator, bool warmup ) {
		// CG_ScoresUp starts the tail only on release. Automatic death
		// boards must not extend past respawn. Both old scoreboards read
		// *fadeColor (white), using expiry to hide the whole board.
		if ( !enabled || scores || review || warmup || ( !alive && !spectator ) ) {
			scoreFadeTime = 0;
		} else if ( held ) {
			scoreFadeTime = now;
		}
		held	= enabled && scores;
		visible = enabled && ( ShowBoardMP( scores, review, alive, spectator, warmup ) ||
							   FadeColorMP( scoreFadeTime, overlayFadeTime, now ) > 0 );
	}
};

constexpr float WarmupScaleMP( int count ) {
	return count == 1 ? 1.25f : count == 2 ? 1.15f : count == 3 ? 1.05f : .9f;
}

constexpr int DuelOpponentMP( int slot, int first, int second ) {
	return slot == first ? second : slot == second ? first : -1;
}
}
