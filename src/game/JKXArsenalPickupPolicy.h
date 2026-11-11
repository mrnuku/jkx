// JK2 pickup policies preserved from historical Arsenal.cpp/Arsenal.h at
// 1b7f5a605. The native SDK owns item touch, presentation and persistence.
#ifndef __GAME_JKX_ARSENAL_PICKUP_POLICY_H__
#define __GAME_JKX_ARSENAL_PICKUP_POLICY_H__

struct jkxArsenalPickupPolicy_t {
	int			slot;
	const char *weapon;
	const char *ammoKey;
	int			maximum;
};

inline const jkxArsenalPickupPolicy_t *JKX_ArsenalPickupPolicy( int slot ) {
	static const jkxArsenalPickupPolicy_t policies[] = { { 3, "weapon_jkx_disruptor", "jkx_ammo_powercell", 300 },
														 { 4, "weapon_jkx_bowcaster", "jkx_ammo_powercell", 300 },
														 { 5, "weapon_jkx_repeater", "jkx_ammo_metal_bolts", 400 },
														 { 6, "weapon_jkx_demp2", "jkx_ammo_powercell", 300 },
														 { 7, "weapon_jkx_flechette", "jkx_ammo_metal_bolts", 400 },
														 { 8, "weapon_jkx_rocket", "", 25 },
														 { 9, "weapon_jkx_thermal", "jkx_ammo_thermal", 10 },
														 { 10, "weapon_jkx_tripmine", "jkx_ammo_tripmine", 10 },
														 { 11, "weapon_jkx_detpack", "jkx_ammo_detpack", 10 },
														 { 12, "weapon_jkx_baton", "", 0 } };
	return slot >= 3 && slot <= 12 ? &policies[ slot - 3 ] : NULL;
}

inline bool JKX_PlanArsenalPickup( const jkxArsenalPickupPolicy_t &policy, bool ammoOnly, int sourceCount, bool owned,
								   int current, int &amount ) {
	amount = 0;
	if ( sourceCount < 0 || sourceCount > 1000000 || current < 0 || current > policy.maximum ||
		 ( ammoOnly && ( policy.slot < 8 || policy.slot > 11 ) ) ) {
		return false;
	}
	if ( ( owned || ammoOnly ) && ( policy.maximum == 0 || current == policy.maximum ) ) {
		return false;
	}
	const int requested = sourceCount > 0 ? sourceCount : ( ammoOnly ? ( policy.slot == 9 ? 4 : 3 ) : 50 );
	const int remaining = policy.maximum - current;
	amount				= requested < remaining ? requested : remaining;
	return true;
}

inline bool JKX_ArsenalPickupExcluded( int flags, int sdkSkill ) {
	const int skill = sdkSkill < 0 ? 0 : ( sdkSkill > 2 ? 2 : sdkSkill );
	return ( flags & ( 1 << ( 8 + skill ) ) ) != 0;
}

#endif
