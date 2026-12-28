// Copyright (C) 2026 JKX
#pragma once

#include "../../weapon/WeaponIdentity.h"

namespace jkx {

// TossClientItems checks the actual throw pose. Charging either fire mode
// in BOTH_THERMAL_READY doesn't put a live detonator in the player's hand.
constexpr bool PrimedThermalSP( weapon_t weapon, int torso, int attack10 ) {
	return weapon == weapon_t::WP_THERMAL && attack10 > 0 && torso == attack10;
}

// Raven backdates the charge by one game frame, regardless of how long
// the thrower was holding fire. The normal thermal minimum still applies.
constexpr int thermalDropChargeSP = 100;

// NPC_ApplyWeaponFireDelay skips the windup for a continuing burst.
constexpr int ThermalDelaySP( int now, int attackDebounceTime, int configured ) {
	return configured > 0 ? configured : ( attackDebounceTime > now ? 0 : 700 );
}

} // namespace jkx
