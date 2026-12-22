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

} // namespace jkx
