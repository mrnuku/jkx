// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"
#include "ItemDefinitions.h"
#include "../weapon/ArsenalPickupPolicy.h"

namespace jkx {
const arenaItemDef_t *FindItemMP( const char *classname, bool academy );
bool InhibitArenaPickup( const char *name );

// AMMO_FORCE is inventory, independent of the Force power meter. Stock
// ammo_types occupies 0..11 of the sixteen native owner snapshot pools.
constexpr int forceAmmoPoolMP = 12;
constexpr int forceAmmoMaxMP  = 100;

constexpr bool CanGrabForceAmmoMP( int reserve ) {
	return reserve >= 0 && reserve < forceAmmoMaxMP;
}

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
	const arenaItemDef_t *item = FindWeaponForSlotMP( slot, academy );
	return item ? item->tag[ academy ] : 0;
}

constexpr bool ArenaWeaponDisabled( int disabled, int slot, bool academy ) {
	const int tag = ArenaWeaponTag( slot, academy );
	return tag > 0 && ( disabled & ( 1 << tag ) );
}

// Both sidearms share the blaster pool. Concussion draws from the same
// metal bolts as the repeater; none of these require a new snapshot field.
constexpr int ArenaAmmoSlot( int slot ) {
	return slot == 0 || slot == 13 ? 1 : slot == 14 ? 5 : slot;
}

inline const char *ArenaReserveKey( int slot ) {
	slot = ArenaAmmoSlot( slot );
	if ( slot == 1 || slot == 8 ) {
		return slot == 1 ? "ammo_blaster" : "ammo_rocketlauncher";
	}
	const arsenalPickupPolicy_t *policy = ArsenalPickupPolicy( slot );
	return policy ? policy->ammoKey : "";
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
	if ( slot == 0 || slot == 1 || ( slot >= 3 && slot <= 7 ) || slot == 13 || slot == 14 ) {
		return 300;
	}
	if ( slot == 8 ) {
		return 25;
	}
	if ( slot >= 9 && slot <= 11 ) {
		return 10;
	}
	return maximum;
}

// BG_CanItemBeGrabbed checks the base limit even in Siege. Only the
// subsequent Add_Ammo honors OpenJK's EF_DOUBLE_AMMO fix.
constexpr int ArenaAmmoAfterPickup( bool academy, int reserve, int maximum, int quantity, bool doubled ) {
	const int limit = academy && doubled ? maximum * 2 : maximum;
	// Pickup_Ammo honors signed counts. The native inventory reserves -1
	// for unlimited ammunition and cannot transmit arbitrary negative debt.
	if ( reserve < 0 ) {
		return reserve;
	}
	if ( academy && reserve >= limit ) {
		return reserve;
	}
	if ( quantity < -reserve ) {
		return 0;
	}
	return quantity > limit - reserve ? limit : reserve + quantity;
}

// Academy tests normal armor capacity before Pickup_Armor. Both games
// then use the item's multiplier and quantity, ignoring the map count.
constexpr int ArenaArmorGain( bool academy, int armor, int maxHealth, const arenaItemDef_t &item ) {
	const int limit = maxHealth * item.tag[ academy ];
	if ( armor >= ( academy ? maxHealth : limit ) ) {
		return 0;
	}
	return limit - armor < item.quantity ? limit - armor : item.quantity;
}

// Pickup_Weapon reads ammo[giTag] for the top-up comparison, then credits
// weaponData[giTag].ammoIndex. Translate those distinct retail indexes separately.
// The station can charge AMMO_EMPLACED (6) without a corresponding item.
constexpr bool CompareEmplacedMP( int slot, bool academy ) {
	return ArenaWeaponTag( slot, academy ) == 6;
}

constexpr int ArenaComparisonSlot( int slot, bool academy ) {
	const arenaItemDef_t *ammo = FindItemByTagMP( arenaItemType_t::AMMO, ArenaWeaponTag( slot, academy ), academy );
	return ammo && ammo->slot[ academy ] >= 0 ? ammo->slot[ academy ] : 0;
}

constexpr int ArenaPickupQuantity( int slot, bool academy = false ) {
	const arenaItemDef_t *item = FindWeaponForSlotMP( slot, academy );
	return item ? item->quantity : 0;
}

// Pickup_Weapon for placed arena weapons. Drops and GT_TEAM always grant the full amount.
constexpr int ArenaWeaponQuantity( int count, int current, bool teamDeathmatch, bool dropped = false ) {
	if ( count < 0 ) {
		return 0;
	}
	const int quantity = count ? count : 100;
	if ( teamDeathmatch || dropped ) {
		return quantity;
	}
	if ( current < quantity - 2147483647 ) {
		return 2147483647;
	}
	return current * 2LL < quantity ? quantity - current : quantity / 2;
}

constexpr int ArenaHealthLimit( int maximum, int quantity ) {
	return quantity == 5 || quantity == 100 ? maximum * 2 : maximum;
}
} // namespace jkx
