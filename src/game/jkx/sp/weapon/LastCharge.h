// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// PM_DoChargedWeapons checks the reserve before the final cost is known.
constexpr bool CanStartChargeSP( int ammo ) {
	return ammo > 0;
}

// Raven shortens the charge when the current reserve cannot pay for it.
// Keep at least one unit. Bowcaster and pistol still owe that full unit.
constexpr int ChargeLimitSP( int ammo, int unit, int maximum ) {
	if ( ammo < 0 || unit <= 0 ) {
		return maximum;
	}
	const int count = ammo / unit;
	return count < 1 ? 1 : count < maximum ? count : maximum;
}

// PM_DoChargingAmmoUsage first shortens the charge by whole units. Only
// the DEMP2 and scoped disruptor can use the last fraction of one unit.
constexpr int LastChargeCostSP( int ammo, int amount ) {
	return ammo >= 0 && ammo < amount ? ammo : amount;
}
}
