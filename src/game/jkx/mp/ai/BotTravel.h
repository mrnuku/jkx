// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// WaitingForNow gives the narrow lift test priority, even when the
// platform is absent. Only the wider approach inhibits nearby switches.
constexpr bool BotLiftApproachMP( float horizontal, float distance ) {
	return horizontal < 64 && distance > 64 && !( horizontal < 16 && distance > 100 );
}

constexpr bool BotUseReadyMP( int now, int noUseTime ) {
	return noUseTime < now;
}

// EA_ResetInput carries the previous jump action, not the net upmove.
// EA_Crouch can cancel a jump in the command without clearing that action.
constexpr bool BotJumpActionMP( bool request, bool jumpedLastFrame ) {
	return request && !jumpedLastFrame;
}

constexpr int BotVerticalMoveMP( bool jump, bool crouch ) {
	return ( jump ? 127 : 0 ) - ( crouch ? 127 : 0 );
}

constexpr bool BotUseNearbyMP( int roll ) {
	return roll >= 1 && roll < 5;
}

// Both releases exempt friendly rockets. The teammate check deliberately
// retains the original strict slot > 0 test, unlike the owner check.
constexpr bool BotIgnoreRocketMP( int slot, int owner, bool sameTeam ) {
	return slot == owner || ( owner > 0 && sameTeam );
}

enum class botFallback_t {
	fire,
	advance,
	turn
};

constexpr botFallback_t BotFallbackMP( bool visibleEnemy, bool clear ) {
	return visibleEnemy ? botFallback_t::fire : clear ? botFallback_t::advance : botFallback_t::turn;
}
}
