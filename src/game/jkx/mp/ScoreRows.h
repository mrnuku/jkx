#pragma once

namespace jkx {

// Both releases throttle the score command on the key-down edge.
constexpr bool RequestScoreRowsMP( bool open, bool previous, int now, int last ) {
	return open && !previous && ( now < last || now - last > 2000 );
}

constexpr int ScorePingMP( bool inGame, int ping ) {
	return !inGame ? -1 : ping < 0 ? 0 : ping > 999 ? 999 : ping;
}

constexpr int ScoreAccuracyMP( int hits, int shots ) {
	// A single shot can hit several opponents.
	return shots > 0 ? int( 100LL * hits / shots ) : 0;
}

constexpr int ScoreGroupMP( bool connecting, bool spectator, int team, int leading ) {
	return connecting ? 3 : spectator ? 2 : team < 0 || team == leading ? 0 : 1;
}

constexpr bool PerfectScoreMP( int deaths, bool teamGame, int red, int blue, bool soleLeader ) {
	// CalculateRanks assigns the SAME rank to every player in a team
	// game. Rank zero means red leads, even for a player on blue.
	return !deaths && ( teamGame ? red > blue : soleLeader );
}

// Raven's scoreboard reads flag bits from the shared powerup mask.
// The native CTF state is global even when the carrier is outside PVS.
constexpr int SCORE_RED_FLAG	 = 1 << 4;
constexpr int SCORE_BLUE_FLAG	 = 1 << 5;
constexpr int SCORE_NEUTRAL_FLAG = 1 << 6;

constexpr int ScorePowerupsMP( bool speed, bool cloak, bool light, bool dark, bool boon, bool ysalamiri ) {
	return ( int( speed ) << 10 ) | ( int( cloak ) << 11 ) | ( int( light ) << 12 ) | ( int( dark ) << 13 ) |
		   ( int( boon ) << 14 ) | ( int( ysalamiri ) << 15 );
}

} // namespace jkx
