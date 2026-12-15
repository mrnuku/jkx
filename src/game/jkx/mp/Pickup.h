#pragma once

namespace jkx {
// Both MP ammoData tables cap blaster cells, power cells and metal bolts at 300.
constexpr int ArenaAmmoLimit( int slot, int maximum ) {
	return slot == 5 || slot == 7 ? 300 : maximum;
}

// Pickup_Weapon for placed arena weapons. GT_TEAM grants the full amount.
constexpr int ArenaWeaponQuantity( int count, int current, bool teamDeathmatch ) {
	if ( count < 0 ) {
		return 0;
	}
	const int quantity = count ? count : 100;
	if ( teamDeathmatch ) {
		return quantity;
	}
	return current * 2 < quantity ? quantity - current : quantity / 2;
}
} // namespace jkx
