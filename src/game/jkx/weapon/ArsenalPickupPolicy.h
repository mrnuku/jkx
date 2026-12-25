// JK2 pickup policies preserved from historical Arsenal.cpp/Arsenal.h at
// 1b7f5a605. The native SDK owns item touch, presentation and persistence.
#ifndef __GAME_ARSENAL_PICKUP_POLICY_H__
#define __GAME_ARSENAL_PICKUP_POLICY_H__

// Outcast ext_data/weapons.dat ammo capacities.
constexpr int ROCKET_AMMO_MAX	= 10;
constexpr int TRIPMINE_AMMO_MAX = 5;
constexpr int DETPACK_AMMO_MAX	= 5;

class idDict;

namespace jkx {
// Add_Ammo and Add_Ammo2 cap only the upper end. Keep the signed remainder
// on the owner when Q4's playable reserve reaches zero. Negative values in
// the native reserve itself mean unlimited ammunition, never a pickup.
constexpr int PickupBalance( int reserve, int remainder, int requested, int accepted ) {
	if ( reserve < 0 || accepted < 0 || ( reserve > 0 && accepted == reserve && requested < 0 ) ) {
		return reserve;
	}
	const long long before = !reserve && remainder < 0 ? remainder : reserve;
	const long long sum	   = before + requested;
	if ( sum < -2147483647LL - 1 ) {
		return -2147483647 - 1;
	}
	return sum < accepted ? int( sum ) : accepted;
}

int GrantAmmo( idDict &args, const char *key, int reserve, int requested, int accepted );
int SignedReserve( const idDict &args, const char *key, int reserve );
void ClearAmmoBalances( idDict &args );

// CG_WeaponCheck tests the two base costs. The remote still has a free
// trigger even when CG_WeaponSelectable requires an existing charge.
constexpr bool WeaponCheck( int ammo, int primary, int alternate ) {
	return ammo < 0 || ammo >= primary || ammo >= alternate;
}

// WPN_AmmoMax and WPN_EnergyPerShot accept zero. A missing table
// uses the caller's defaults, while a loaded, zeroed weapon row is free.
constexpr int AmmoParameterSP( int value, int fallback ) {
	return value >= 0 && value <= 1000 ? value : fallback;
}
}

struct arsenalPickupPolicy_t {
	int			slot;
	const char *weapon;
	const char *ammoKey;
	int			maximum;
};

inline const arsenalPickupPolicy_t *ArsenalPickupPolicy( int slot ) {
	static const arsenalPickupPolicy_t policies[] = { { 3, "weapon_disruptor", "ammo_powercell", 300 },
													  { 4, "weapon_bowcaster", "ammo_powercell", 300 },
													  { 5, "weapon_repeater", "ammo_metal_bolts", 400 },
													  { 6, "weapon_demp2", "ammo_powercell", 300 },
													  { 7, "weapon_flechette", "ammo_metal_bolts", 400 },
													  { 8, "weapon_rocket", "", ROCKET_AMMO_MAX },
													  { 9, "weapon_thermal", "ammo_thermal", 10 },
													  { 10, "weapon_tripmine", "ammo_tripmine", TRIPMINE_AMMO_MAX },
													  { 11, "weapon_detpack", "ammo_detpack", DETPACK_AMMO_MAX },
													  { 12, "weapon_baton", "", 0 } };
	static const arsenalPickupPolicy_t concussion = { 14, "weapon_concussion_rifle", "ammo_metal_bolts", 400 };
	if ( slot == concussion.slot ) {
		return &concussion;
	}
	return slot >= 3 && slot <= 12 ? &policies[ slot - 3 ] : nullptr;
}

namespace jkx {
// Pickup_Weapon ignores the map count on a placed gun. A dropped gun can
// give ownership with no ammo. Loose ammunition honors a later script count.
constexpr int PickupQuantitySP( bool ammoOnly, bool dropped, int quantity, int count ) {
	return ammoOnly ? ( count ? count : quantity ) : ( dropped ? count : ( quantity ? quantity : 50 ) );
}

// Raven adds signed counts. Q4 reserves negative ammo for infinite fire,
// so a reduction can empty a reserve but must never grant infinite ammo.
constexpr int AmmoPickupDeltaSP( int reserve, int maximum, int requested ) {
	return requested < -reserve ? -reserve : requested > maximum - reserve ? maximum - reserve : requested;
}

constexpr int AmmoAfterPickupSP( int reserve, int maximum, int requested, bool newWeapon ) {
	if ( reserve < 0 || maximum < 0 || ( reserve >= maximum && !newWeapon ) ) {
		return -1;
	}
	return reserve + AmmoPickupDeltaSP( reserve, maximum, requested );
}
}

inline bool PlanArsenalPickup( const arsenalPickupPolicy_t &policy, bool ammoOnly, int sourceCount, bool owned,
							   int current, int &amount, bool dropped = false, int quantity = -1,
							   int *request = nullptr ) {
	amount = 0;
	if ( sourceCount < -1000000 || sourceCount > 1000000 || current < 0 || current > policy.maximum ||
		 ( ammoOnly && ( policy.slot < 8 || policy.slot > 11 ) ) ) {
		return false;
	}
	// BG_CanItemBeGrabbed grants a missing deployable even with a full reserve.
	// Loose rockets supply ammunition only.
	const bool newWeapon = !owned && ( !ammoOnly || policy.slot != 8 );
	if ( quantity < 0 ) {
		quantity = ammoOnly ? ( policy.slot == 9 ? 4 : 3 ) : 50;
	}
	const int requested = jkx::PickupQuantitySP( ammoOnly, dropped, quantity, sourceCount );
	if ( request ) {
		*request = requested;
	}
	const int after = jkx::AmmoAfterPickupSP( current, policy.maximum, requested, newWeapon );
	if ( after < 0 ) {
		return false;
	}
	amount = after - current;
	return true;
}

inline bool ArsenalPickupExcluded( int flags, int sdkSkill ) {
	const int skill = sdkSkill < 0 ? 0 : ( sdkSkill > 2 ? 2 : sdkSkill );
	return ( flags & ( 1 << ( 8 + skill ) ) ) != 0;
}

#endif
