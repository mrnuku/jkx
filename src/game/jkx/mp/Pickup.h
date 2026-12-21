#pragma once

#include "../GameVariant.h"

namespace jkx {
bool InhibitArenaPickup( const char *name );

// Outcast G_SpawnItem registers the pickup before FinishSpawningItem
// applies the weapon mask. Academy tests the mask first. Both register
// ammunition and deployables before saber-only play removes them.
constexpr bool RegisterInhibitedItem( gameVariant_t variant, bool weapon ) {
	return variant == gameVariant_t::JK2MP || ( variant == gameVariant_t::JK3MP && !weapon );
}

// HasSetSaberOnly includes the non-selectable emplacement and turret bits.
constexpr bool HasSetSaberOnly( int disabled, bool academy ) {
	const int weapons = ( 1 << ( academy ? 19 : 16 ) ) - 1;
	const int others  = weapons & ~( 1 | ( 1 << ( academy ? 3 : 2 ) ) );
	return ( disabled & others ) == others;
}

constexpr int ArenaWeaponTag( int slot, bool academy ) {
	if ( academy ) {
		constexpr int tags[] = { 4, 5, 3, 6, 7, 8, 9, 10, 11, 12, 13, 14, 2, 16, 15, 1 };
		return slot >= 0 && slot < 16 ? tags[ slot ] : 0;
	}
	return slot == 1 ? 4 : slot + 2;
}

constexpr bool ArenaWeaponDisabled( int disabled, int slot, bool academy ) {
	const bool mapped = academy ? slot >= 0 && slot < 16 : slot == 1 || ( slot >= 3 && slot <= 11 );
	return mapped && ( disabled & ( 1 << ArenaWeaponTag( slot, academy ) ) );
}

// Both sidearms share the blaster pool. Concussion draws from the same
// metal bolts as the repeater; none of these require a new snapshot field.
constexpr int ArenaAmmoSlot( int slot ) {
	return slot == 0 || slot == 13 ? 1 : slot == 14 ? 5 : slot;
}

// Academy tests the base ammoData maximum even for a double-ammo class.
// Ordinary dropped guns can still be scavenged at full reserve in both games.
constexpr bool CanGrabDroppedWeapon( bool academy, int slot, int reserve, int maximum ) {
	return !academy || slot < 9 || slot > 11 || reserve < maximum;
}

// BG_CanItemBeGrabbed exempts all three explosive weapons from weapon stay.
// Their ammo gate is the same for placed and dropped weapons.
constexpr bool CanGrabArenaWeapon( bool academy, int slot, bool owned, int reserve, int maximum ) {
	return ( !owned || ( slot >= 9 && slot <= 11 ) ) && CanGrabDroppedWeapon( academy, slot, reserve, maximum );
}

// Both MP ammoData tables cap blaster cells, power cells and metal bolts at 300.
constexpr int ArenaAmmoLimit( int slot, int maximum ) {
	if ( slot == 8 ) {
		return 25;
	}
	if ( slot >= 9 && slot <= 11 ) {
		return 10;
	}
	return slot == 5 || slot == 7 || slot == 14 ? 300 : maximum;
}

// Pickup_Weapon reads ammo[giTag] for the top-up comparison, then credits
// weaponData[giTag].ammoIndex. Translate those distinct retail indexes separately.
// Unused and emplacement reserves are zero in an on-foot match.
constexpr int ArenaComparisonSlot( int slot, bool academy ) {
	const int tag = ArenaWeaponTag( slot, academy );
	switch ( tag ) {
		case 4:
			return 5; // AMMO_METAL_BOLTS
		case 5:
			return 8; // AMMO_ROCKETS
		case 7:
			return 9; // AMMO_THERMAL
		case 8:
			return 10; // AMMO_TRIPMINE
		case 9:
			return 11; // AMMO_DETPACK
		default:
			return 0;
	}
}

constexpr int ArenaPickupQuantity( int slot ) {
	if ( slot == 14 ) {
		return 50;
	}
	return slot == 9 ? 4 : slot == 8 || slot == 10 || slot == 11 ? 3 : 100;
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
