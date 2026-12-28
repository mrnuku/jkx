// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

enum class walkerOrder_t {
	Idle,
	Patrol,
	Hold,
	Hunt
};

// Both campaign ATST_Hunt implementations ignore visible and advance.
// The 128-unit advance test in ATST_Attack never cancels a chase.
constexpr walkerOrder_t WalkerOrderSP( bool enemy, bool look, bool chase ) {
	if ( enemy ) {
		return chase ? walkerOrder_t::Hunt : walkerOrder_t::Hold;
	}
	return look ? walkerOrder_t::Patrol : walkerOrder_t::Idle;
}

// ATST_Hunt sets the enemy as a goal only when there isn't already one.
constexpr bool WalkerFollowsMarkerSP( walkerOrder_t order, int status ) {
	return order != walkerOrder_t::Hold && status == 0;
}

constexpr float WalkerSightRangeSP( bool academy, float range ) {
	return !academy && range < 1024.0f ? 1024.0f : range;
}

// ATST_Attack truncates the horizontal squared distance before choosing
// the weapon bank. Keep the comparison safe even for very distant actors.
constexpr bool WalkerSideBankSP( float horizontalSquared ) {
	return horizontalSquared >= 640.0f * 640.0f + 1.0f;
}

constexpr bool WalkerSuspicionSP( int now, int deadline ) {
	return now <= deadline && deadline - now <= 500;
}

} // namespace jkx
