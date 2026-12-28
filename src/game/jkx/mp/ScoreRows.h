// Copyright (C) 2026 JKX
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

// Raven's scoreboard uses the session team. Native review and elimination
// move contestants to spectator cameras without removing them from the match.
constexpr bool ScoreSpectatorMP( bool connected, bool ranked, bool spectatorCamera ) {
	return connected ? !ranked : spectatorCamera;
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

constexpr int ScoreForceEffectsMP( bool academy, int now, int throwReady, bool pull, int gripUntil, int dodgeUntil ) {
	// ClientEndFrame clears expired powerups strictly after their deadline.
	// Both titles share PW_DISINT_4 between throws and Grip. Academy also
	// records PW_PULL in the slot Outcast reserves for PW_HASTE.
	const bool throwing = throwReady > 0 && throwReady >= now;
	const bool gripping = gripUntil > 0 && gripUntil >= now;
	// Jedi_DodgeEvasion sets PW_SPEEDBURST for the first 100 ms of the
	// 300 ms dodge. The pose deadline is already on the enhancement event.
	const bool burst = dodgeUntil > 0 && now >= dodgeUntil - 300 && now <= dodgeUntil - 200;
	return ( int( academy && throwing && pull ) << 3 ) | ( int( burst ) << 8 ) | ( int( throwing || gripping ) << 9 );
}

} // namespace jkx
