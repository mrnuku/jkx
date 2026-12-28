// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
struct flagPossessionMP_t {
	bool haveEnemy;
	bool lostOwn;
};

// CG_YourTeamHasFlag and CG_OtherTeamHasFlag read the displayed
// player's team, including when a spectator follows the other side.
constexpr flagPossessionMP_t FlagPossessionMP( bool redPlayer, bool redTaken, bool blueTaken ) {
	return redPlayer ? flagPossessionMP_t{ blueTaken, redTaken } : flagPossessionMP_t{ redTaken, blueTaken };
}

struct flagStatusMP_t {
	int	 x;
	int	 y;
	bool red;
	bool crossed;
};

// Both games put the stolen enemy flag first. A dropped flag consumes
// no slot, so a lone warning remains at the first position.
constexpr flagStatusMP_t FlagStatusMP( bool academy, bool redPlayer, bool own, bool haveEnemy ) {
	const int offset = own && haveEnemy ? 36 : 2;
	return { academy ? 60 : offset, academy ? 290 - offset : 365, own == redPlayer, own };
}

constexpr bool FlagTakeSoundMP( bool otherAtBase, int lastTaken, int now ) {
	return otherAtBase || lastTaken <= now - 10000;
}

// Academy CG_GetCTFMessageEvent drops the unnamed return message.
// The return sound is a separate EV_GLOBAL_TEAM_SOUND in both games.
constexpr bool FlagReturnTextMP( bool academy, bool recovered, bool timeout ) {
	return !timeout && ( recovered || !academy );
}
}
