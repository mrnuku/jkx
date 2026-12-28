// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr float DUEL_RANGE		  = 256.0f;
constexpr int	DUEL_COUNTDOWN_MS = 2000;
constexpr int	DUEL_CHALLENGE_MS = 5000;
constexpr int	DUEL_COOLDOWN_MS  = 10000;

// Both arenas, WP_SabersCheckLock. A normal free-for-all has no paired contests.
constexpr bool SaberLockMode( bool tournament, bool mutualDuel ) {
	return tournament || mutualDuel;
}

// Cmd_Kill_f in Outcast tournament always protects an active contest.
// Academy adds the server switch for Duel and Power Duel.
constexpr bool AllowDuelSuicideMP( bool academy, bool allow, bool live, int playing ) {
	return !live || playing <= 1 || ( academy && allow );
}

// Cmd_EngageDuel_f deliberately permits an unholstered saber. The
// outstanding challenge blocks another attempt through the last tick.
constexpr bool CanChallengeMP( bool enabled, bool teamGame, bool duelMode, bool saber, bool saberThrown, bool active,
							   int duelTime, int now ) {
	return enabled && !teamGame && !duelMode && saber && !saberThrown && !active && duelTime < now;
}

constexpr bool DuelTargetMP( int health, bool saber, bool saberThrown, bool active ) {
	return health > 0 && saber && !saberThrown && !active;
}

// Pending invitations use slot + 1 so an unset invitation cannot match
// player zero. The challenged player's cooldown does not prevent acceptance.
constexpr bool CanAcceptMP( int inviterSlotPlusOne, int challengedSlotPlusOne, int until, int now ) {
	return inviterSlotPlusOne > 0 && inviterSlotPlusOne == challengedSlotPlusOne && until >= now;
}

constexpr bool DuelCountdownMP( int until, int now ) {
	return until > 0 && until >= now;
}

constexpr bool DuelSeparatedMP( float distance ) {
	return distance >= 1024.0f;
}

// Do not award the first survivor while the other player's command
// for the same simulation frame could still produce a draw.
constexpr bool DuelDeathReadyMP( bool dead, int deathFrame, int frame ) {
	return dead && deathFrame != frame;
}

constexpr int DuelSurvivorHealthMP( int health, int maximum ) {
	return health > 0 && health < maximum ? maximum : health;
}

// Combat passes ordinary client numbers and -1 for no active opponent.
// Check each participant independently, including during asymmetric cleanup.
constexpr bool DuelIgnoresShotMP( int opponent, int shooter ) {
	return opponent >= 0 && opponent != shooter;
}

constexpr bool DuelIsolatedMP( int first, int firstOpponent, int second, int secondOpponent ) {
	return DuelIgnoresShotMP( firstOpponent, second ) || DuelIgnoresShotMP( secondOpponent, first );
}

// G_Damage applies this restriction only between clients. World damage
// and hits on non-client objects bypass it at the call site.
constexpr bool DuelDamageAllowedMP( int first, int firstOpponent, int second, int secondOpponent, bool saber ) {
	return ( firstOpponent < 0 && secondOpponent < 0 ) ||
		   ( saber && !DuelIsolatedMP( first, firstOpponent, second, secondOpponent ) );
}

// BG_CanUseFPNow keeps Throw in Outcast only. Both releases preserve
// Push as a saber-lock escape.
constexpr bool DuelPowerAllowedMP( bool academy, bool levitation, bool saberCombat, bool saberThrow, bool push,
								   bool saberLock ) {
	return levitation || saberCombat || ( !academy && saberThrow ) || ( push && saberLock );
}

} // namespace jkx
