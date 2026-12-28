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

// DeathFX runs for both autonomous walkers and the player as CLASS_ATST.
// Only the empty shell uses misc_atst_die, with one blast near the ground.
struct walkerDeathSP_t {
	int count;
	int height;
	int right;
};

constexpr walkerDeathSP_t WalkerDeathSP( bool autonomous, bool occupied ) {
	return autonomous || occupied ? walkerDeathSP_t{ 2, 180, 20 } : walkerDeathSP_t{ 1, -15, 0 };
}
} // namespace jkx
