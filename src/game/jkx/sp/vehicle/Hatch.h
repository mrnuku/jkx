#pragma once

namespace jkx {
// NPC_Begin applies the difficulty bonus only to a profile's base health.
constexpr int WalkerHealthSP( int authored, int base, int skill ) {
	return authored ? authored : base + base * skill / 4;
}

// misc_atst_use checks the support entity, not a particular hatch polygon.
constexpr bool WalkerBoardSP( bool player, bool supported ) {
	return player && supported;
}

constexpr bool WalkerEjectSP( bool forced, bool standing ) {
	return forced || standing;
}
} // namespace jkx
