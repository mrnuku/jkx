// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

enum class drainActionMP_t {
	Idle,
	Start,
	Sustain,
	Stop
};

// WP_ForcePowersUpdate expires the old duration before WP_ForcePowerRun
// gets to renew it. Even rank one requires the button to remain held.
constexpr drainActionMP_t DrainActionMP( int rank, bool held, bool busy, int now, int energy, int until, int handUntil,
										 int ready ) {
	const bool usable = held && rank >= 1 && rank <= 3 && energy >= 25;
	if ( !until ) {
		return usable && !busy && now >= ready ? drainActionMP_t::Start : drainActionMP_t::Idle;
	}
	return usable && now <= until && now <= handUntil ? drainActionMP_t::Sustain : drainActionMP_t::Stop;
}

constexpr int DrainCooldownMP( int rank ) {
	return rank < 2 ? 3000 : 1500;
}

constexpr int DrainCostMP( bool academy, int rank, bool hitClient ) {
	// A failed line trace returns before payment. The arc always completes.
	return rank < 3 && !hitClient ? 0 : academy ? 5 : 1;
}

constexpr bool DrainFriendlyMP( bool academy, bool arc, bool friendlyFire ) {
	// Outcast filters teammates out of the arc before ForceDrainDamage,
	// even on friendly fire servers. The narrow ray uses the damage gate.
	return friendlyFire && ( !arc || academy );
}

constexpr int DrainAmountMP( int rank, int absorb ) {
	// WP_AbsorbConversion returns -1 when Absorb isn't active.
	return absorb < 0 ? rank + 1 : absorb;
}

constexpr int DrainHealMP( int health, int maximum, int amount ) {
	// Heal by the nominal damage, even if the victim had just one point left.
	return health <= 0 || health >= maximum ? health : health + amount > maximum ? maximum : health + amount;
}

constexpr bool DrainSoundMP( bool academy, int now, int ready ) {
	return !academy || now > ready;
}

inline constexpr float drainRadiusMP = 512.0f;

} // namespace jkx
