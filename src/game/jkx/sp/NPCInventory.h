#pragma once

#include "../weapon/WeaponIdentity.h"
#include "../weapon/ArsenalPickupPolicy.h"

class idDict;

namespace jkx {
// Use the same reserve for all weapons with the same weapons.dat ammoIndex.
// Keep these independent of Q4 weapon slots and the MP wire identifiers.
struct npcAmmo_t {
	const char *key;
	int			maximum;
};

constexpr npcAmmo_t NPCAmmo( weapon_t weapon ) {
	switch ( weapon ) {
		case weapon_t::WP_BLASTER:
		case weapon_t::WP_BRYAR_PISTOL:
		case weapon_t::WP_BLASTER_PISTOL:
		case weapon_t::WP_JAWA:
			return { "ammo_blaster", 300 };
		case weapon_t::WP_BOWCASTER:
		case weapon_t::WP_DISRUPTOR:
		case weapon_t::WP_DEMP2:
		// Both campaigns assign melee to the power cell pool. NPC_SetWeapons
		// seeds that reserve even though a punch costs no ammunition.
		case weapon_t::WP_MELEE:
		case weapon_t::WP_TUSKEN_RIFLE:
		case weapon_t::WP_TUSKEN_STAFF:
		case weapon_t::WP_NOGHRI_STICK:
		case weapon_t::WP_SCEPTER:
			return { "ammo_powercell", 300 };
		case weapon_t::WP_REPEATER:
		case weapon_t::WP_FLECHETTE:
		case weapon_t::WP_CONCUSSION:
			return { "ammo_metal_bolts", 400 };
		case weapon_t::WP_ROCKET_LAUNCHER:
			return { "ammo_rocketlauncher", 10 };
		case weapon_t::WP_THERMAL:
			return { "ammo_thermal", 10 };
		case weapon_t::WP_TRIP_MINE:
			return { "ammo_tripmine", 5 };
		case weapon_t::WP_DET_PACK:
			return { "ammo_detpack", 5 };
		default:
			return { nullptr, 0 };
	}
}

constexpr int NPCAmmoMax( weapon_t weapon ) {
	return NPCAmmo( weapon ).maximum;
}

constexpr int NPCWeaponBit( weapon_t weapon ) {
	return weapon == weapon_t::WP_NONE ? 0 : 1 << int( weapon );
}

constexpr bool AmmoGrantsWeapon( weapon_t weapon ) {
	return weapon == weapon_t::WP_THERMAL || weapon == weapon_t::WP_TRIP_MINE || weapon == weapon_t::WP_DET_PACK;
}

// BG_CanItemBeGrabbed tests new ownership before rejecting a full pool.
// Pickup_Weapon ignores count unless the item was dropped. Pickup_Ammo
// uses count whenever it is nonzero.
constexpr int NPCAmmoAfterPickup( weapon_t weapon, bool owned, bool ammoOnly, bool dropped, int reserve, int quantity,
								  int count, int maximum = -1 ) {
	if ( maximum < 0 ) {
		maximum = NPCAmmoMax( weapon );
	}
	if ( weapon == weapon_t::WP_NONE || reserve < 0 ||
		 ( reserve >= maximum && ( owned || ( ammoOnly && !AmmoGrantsWeapon( weapon ) ) ) ) ) {
		return -1;
	}
	const int amount = PickupQuantitySP( ammoOnly, dropped, quantity, count );
	if ( amount < 0 ) {
		return -1;
	}
	if ( !amount ) {
		return reserve;
	}
	return amount >= maximum - reserve ? maximum : reserve + amount;
}

int NPCAmmoCount( const idDict &args, weapon_t weapon );
void SetNPCAmmo( idDict &args, weapon_t weapon, int amount );
}
