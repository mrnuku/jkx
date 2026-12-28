// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// A weak attachment protects teammates only. In team games it can still
// start a grudge for a fallen opponent, but never against a teammate.
constexpr bool BotProtects( int level, bool teammate ) {
	return level >= 2 || ( level >= 0 && teammate );
}

constexpr bool BotMourns( int level, bool teamGame, bool teammateKilled ) {
	return teamGame ? level >= 0 && !teammateKilled : level >= 2;
}

constexpr bool BotClaimsKill( int victim, int target, int lastAttacked ) {
	return victim != -1 && target == victim && lastAttacked == victim;
}

// Raven draws in [0, count+1], then clamps to one-based lines. Both
// ends of the group are therefore twice as likely as an interior line.
constexpr int BotChatLine( int count, int roll ) {
	return roll <= 1 ? 0 : roll >= count ? count - 1 : roll - 1;
}

constexpr bool BotTyping( int now, int deadline, bool visible ) {
	return !visible && deadline > now;
}
}
