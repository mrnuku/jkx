// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr bool PatrolDue( int now, int debounce ) {
	return now > debounce;
}

constexpr int PatrolDeadline( int now, float vigilance ) {
	return now + int( vigilance * 1000 );
}

constexpr bool GuardScan( float draw ) {
	return draw < 0.5f;
}

enum class guardSearch_t {
	None,
	Nearest,
	PlayerFirst
};

// NPC_BSStandGuard skips the zero (free) team. NPC_PickEnemy also
// rejects neutral, and gives slot zero first refusal only for TEAM_PLAYER.
constexpr guardSearch_t GuardSearch( bool freeTeam, bool neutral, bool playerTeam ) {
	return freeTeam || neutral ? guardSearch_t::None : playerTeam ? guardSearch_t::PlayerFirst : guardSearch_t::Nearest;
}

} // namespace jkx
